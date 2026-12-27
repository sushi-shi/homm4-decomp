/*
 * The browser build's side of the page (docs/porting.md): the installed
 * game as the read-only folder /game, the program's calls that wait for
 * its pieces, and the end of the program.
 *
 * The installed game is about a gigabyte (VIDEO.VID alone is 600 MB) and
 * stays where it is: in the folder the player chose, or on the server
 * that offers the page. A file of /game is read in pieces of CHUNK bytes,
 * fetched when the game first reads them and kept in memory, outside the
 * program's heap, up to BUDGET bytes; the pieces read longest ago go
 * first. A read that follows the last one also fetches the next pieces
 * ahead of time, for the movies and the music.
 *
 *     source (File or URL)   |....|....|....|....|....|....|  CHUNK each
 *     kept in memory              ####      ####  ####         <= BUDGET
 *     a read of the game            [=======]                  waits for
 *                                                              the missing
 *                                                              pieces
 *
 * The file system's own read is synchronous and only copies out of the
 * kept pieces. Before it, the program asks homm4_data_missing, and if
 * something is missing waits in homm4_data_fetch, which Asyncify lets
 * return to the browser while the pieces arrive (src/Platform/Web).
 *
 * A file of the mount is { path, size, mtime, read(offset, length) },
 * where read returns a promise of the bytes. The page builds them from
 * the player's folder or from the packaged data's index.
 */
addToLibrary({
  $H4DATA__deps: ['$FS'],
  $H4DATA__postset: 'Module["H4DATA"] = H4DATA;',
  $H4DATA: {
    CHUNK: 256 * 1024,
    BUDGET: 96 * 1024 * 1024,
    AHEAD: 4,
    DIR_MODE: {{{ cDefs.S_IFDIR | 0o555 }}},
    FILE_MODE: {{{ cDefs.S_IFREG | 0o444 }}},
    // Pieces by "file:index", in the order of their last use.
    pieces: new Map(),
    kept: 0,
    // Pieces on their way, by the same key.
    coming: new Map(),
    // The pieces of the read in progress, which are never let go.
    pinned: new Set(),
    files: [],
    // What the page shows while the game waits for its data.
    fetched: 0,
    waits: 0,

    mount(mount) {
      var root = H4DATA.createNode(null, '/', H4DATA.DIR_MODE, 0);
      var folders = new Map([['', root]]);
      var folder = (path) => {
        if (folders.has(path)) return folders.get(path);
        var slash = path.lastIndexOf('/');
        var parent = folder(slash < 0 ? '' : path.slice(0, slash));
        var node = H4DATA.createNode(parent, path.slice(slash + 1), H4DATA.DIR_MODE, 0);
        folders.set(path, node);
        return node;
      };
      for (var file of mount.opts.files) {
        var slash = file.path.lastIndexOf('/');
        var parent = folder(slash < 0 ? '' : file.path.slice(0, slash));
        var node = H4DATA.createNode(parent, file.path.slice(slash + 1), H4DATA.FILE_MODE, 0);
        node.h4file = H4DATA.files.length;
        node.size = file.size;
        node.atime = node.mtime = node.ctime = file.mtime || Date.now();
        H4DATA.files.push({ source: file, lastPiece: -2, fetched: 0 });
      }
      return root;
    },

    createNode(parent, name, mode, dev) {
      var node = FS.createNode(parent, name, mode, dev);
      node.node_ops = H4DATA.node_ops;
      node.stream_ops = H4DATA.stream_ops;
      node.atime = node.mtime = node.ctime = Date.now();
      node.size = 4096;
      node.contents = {};
      if (parent) parent.contents[name] = node;
      return node;
    },

    node_ops: {
      getattr(node) {
        return {
          dev: 1, ino: node.id, mode: node.mode, nlink: 1, uid: 0, gid: 0, rdev: 0,
          size: node.size,
          atime: new Date(node.atime), mtime: new Date(node.mtime), ctime: new Date(node.ctime),
          blksize: 4096, blocks: Math.ceil(node.size / 4096),
        };
      },
      setattr(node, attr) {
        throw new FS.ErrnoError({{{ cDefs.EROFS }}});
      },
      lookup(parent, name) {
        throw new FS.ErrnoError({{{ cDefs.ENOENT }}});
      },
      mknod(parent, name, mode, dev) {
        throw new FS.ErrnoError({{{ cDefs.EROFS }}});
      },
      rename(oldNode, newDir, newName) {
        throw new FS.ErrnoError({{{ cDefs.EROFS }}});
      },
      unlink(parent, name) {
        throw new FS.ErrnoError({{{ cDefs.EROFS }}});
      },
      rmdir(parent, name) {
        throw new FS.ErrnoError({{{ cDefs.EROFS }}});
      },
      readdir(node) {
        return ['.', '..', ...Object.keys(node.contents)];
      },
      symlink(parent, newName, oldPath) {
        throw new FS.ErrnoError({{{ cDefs.EROFS }}});
      },
    },

    stream_ops: {
      read(stream, buffer, offset, length, position) {
        var node = stream.node;
        if (position >= node.size) return 0;
        var end = Math.min(node.size, position + length);
        var at = position;
        while (at < end) {
          var index = Math.floor(at / H4DATA.CHUNK);
          var piece = H4DATA.pieces.get(node.h4file + ':' + index);
          if (!piece) {
            // homm4_data_fetch should have brought it.
            err(`/game: ${H4DATA.files[node.h4file].source.path} read at ${at} before it arrived`);
            throw new FS.ErrnoError({{{ cDefs.EIO }}});
          }
          var from = at - index * H4DATA.CHUNK;
          var count = Math.min(piece.length - from, end - at);
          buffer.set(piece.subarray(from, from + count), offset + (at - position));
          at += count;
        }
        return end - position;
      },
      write(stream, buffer, offset, length, position) {
        throw new FS.ErrnoError({{{ cDefs.EBADF }}});
      },
      llseek(stream, offset, whence) {
        var position = offset;
        if (whence === {{{ cDefs.SEEK_CUR }}}) position += stream.position;
        else if (whence === {{{ cDefs.SEEK_END }}} && FS.isFile(stream.node.mode)) position += stream.node.size;
        if (position < 0) throw new FS.ErrnoError({{{ cDefs.EINVAL }}});
        return position;
      },
    },

    // The pieces [first, last] of a read of length bytes at position of
    // the stream behind descriptor, or null when it is not one of /game.
    span(descriptor, position, length) {
      var stream = FS.getStream(descriptor);
      if (!stream || stream.node.h4file === undefined) return null;
      if (position < 0) position = stream.position;
      var size = stream.node.size;
      if (position >= size || length <= 0) return null;
      var end = Math.min(size, position + length);
      return {
        file: stream.node.h4file,
        first: Math.floor(position / H4DATA.CHUNK),
        last: Math.floor((end - 1) / H4DATA.CHUNK),
      };
    },

    missing(descriptor, position, length) {
      H4DATA.pinned.clear();
      var span = H4DATA.span(descriptor, position, length);
      if (!span) return 0;
      var absent = false;
      for (var index = span.first; index <= span.last; index++) {
        var key = span.file + ':' + index;
        var piece = H4DATA.pieces.get(key);
        H4DATA.pinned.add(key);
        if (piece) {
          // The newest use goes last.
          H4DATA.pieces.delete(key);
          H4DATA.pieces.set(key, piece);
        } else {
          absent = true;
        }
      }
      if (!absent) H4DATA.ahead(span);
      return absent ? 1 : 0;
    },

    // Fetches piece index of file once, however many reads want it.
    piece(file, index) {
      var key = file + ':' + index;
      if (H4DATA.pieces.has(key)) return Promise.resolve();
      if (H4DATA.coming.has(key)) return H4DATA.coming.get(key);
      var source = H4DATA.files[file].source;
      var start = index * H4DATA.CHUNK;
      var length = Math.min(H4DATA.CHUNK, source.size - start);
      var promise = Promise.resolve(source.read(start, length)).then((bytes) => {
        var piece = bytes instanceof Uint8Array ? bytes : new Uint8Array(bytes);
        if (piece.length !== length) {
          throw new Error(`${source.path}: ${piece.length} bytes at ${start}, not ${length}`);
        }
        H4DATA.coming.delete(key);
        H4DATA.pieces.set(key, piece);
        H4DATA.kept += piece.length;
        H4DATA.fetched += piece.length;
        H4DATA.files[file].fetched += piece.length;
        H4DATA.trim();
      }, (error) => {
        H4DATA.coming.delete(key);
        throw error;
      });
      H4DATA.coming.set(key, promise);
      return promise;
    },

    // Lets go of the pieces used longest ago, but not those of the read
    // in progress.
    trim() {
      for (var [key, piece] of H4DATA.pieces) {
        if (H4DATA.kept <= H4DATA.BUDGET) break;
        if (H4DATA.pinned.has(key)) continue;
        H4DATA.pieces.delete(key);
        H4DATA.kept -= piece.length;
      }
    },

    // A read that follows the file's last one is probably a stream: ask
    // for the next pieces now, without waiting for them.
    ahead(span) {
      var file = H4DATA.files[span.file];
      var sequential = span.first === file.lastPiece || span.first === file.lastPiece + 1;
      file.lastPiece = span.last;
      if (!sequential) return;
      var pieces = Math.ceil(file.source.size / H4DATA.CHUNK);
      for (var index = span.last + 1; index <= span.last + H4DATA.AHEAD && index < pieces; index++) {
        H4DATA.piece(span.file, index).catch((error) => err(`/game: ${error}`));
      }
    },

    async fetch(descriptor, position, length) {
      var span = H4DATA.span(descriptor, position, length);
      if (!span) return;
      H4DATA.waits++;
      var wanted = [];
      for (var index = span.first; index <= span.last; index++) {
        H4DATA.pinned.add(span.file + ':' + index);
        wanted.push(H4DATA.piece(span.file, index));
      }
      H4DATA.ahead(span);
      try {
        await Promise.all(wanted);
      } finally {
        H4DATA.waits--;
      }
    },
  },

  homm4_data_missing__deps: ['$H4DATA'],
  homm4_data_missing: (descriptor, position, length) => H4DATA.missing(descriptor, position, length),

  homm4_data_fetch__deps: ['$H4DATA', '$Asyncify'],
  homm4_data_fetch__async: true,
  homm4_data_fetch: (descriptor, position, length) => Asyncify.handleAsync(async () => {
    try {
      await H4DATA.fetch(descriptor, position, length);
    } catch (error) {
      // The read then fails with EIO, as a damaged disc would.
      err(`/game: ${error}`);
    }
  }),

  // The game has ended (src/platform/web/page.cpp). From here on the runtime
  // may end too, which the page had forbidden.
  homm4_exited: (status, atOnce) => {
    noExitRuntime = false;
    runtimeKeepaliveCounter = 0;
    // After _Exit nothing of the program runs any more, the functions of
    // atexit and the destructors of its static objects included.
    if (atOnce) runtimeExited = true;
    Module['homm4Exited']?.(status);
  },
});
