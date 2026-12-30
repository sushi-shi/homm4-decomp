#!/usr/bin/env node
// The browser build's test: the page of the build in a headless, silent
// Chromium, through the DevTools protocol.
//
//     node web/test/browser-test.mjs --page DIR --data HOMM4_DATA --chromium PATH --work DIR
//         --run NAME=FILE.replay [--run NAME=FILE.replay ...]
//         [--user DIR] [--reference DIR] [--input] [--pace NAME] [--sound NAME] [--limit SECONDS]
//         [--saved NAME=FILE] [--differ NAME=SHOT,SHOT] [--folder]
//
// The installed game is packaged as links by tools/package_web_data.py and
// served by web/serve.mjs; with --folder it is not packaged, and the page
// gets its folder as the player's choice, read through File objects. Each --run loads the page anew in the same
// browser and plays one input replay on the game's own clock. The player's
// folder is IndexedDB and stays from run to run, so a game saved in one
// run can be loaded in the next. The page writes the screenshots to its
// file system; the test copies them and the player's folder to
// WORK/NAME/shots and WORK/NAME/user.
//
// --user DIR puts the files of DIR into the player's folder before the
// first run, for a game that was saved elsewhere. --reference DIR compares
// every screenshot with DIR/NAME/shots of another build and names each that
// differs; that does not fail the test. --input loads the page once more
// without a replay and presses Start, a menu button and a key with real
// pointer and keyboard events. --pace NAME plays that run at the host's
// pace, --sound NAME also writes that run's sound to WORK/NAME/shots/mix.wav.
// --saved NAME=FILE fails unless that run leaves FILE in the player's folder,
// --differ NAME=SHOT,SHOT unless those two screenshots of it show different
// screens.
// A run that has not ended after --limit seconds (600) fails, and the
// game's screen of that moment is written to WORK/NAME/stuck.bmp.
//
// Without data or a browser the test says "skipped:" and passes.
import { spawn, spawnSync } from 'node:child_process';
import { existsSync, mkdirSync, promises as fs, rmSync, symlinkSync } from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

import { serve } from '../serve.mjs';

const here = path.dirname(fileURLToPath(import.meta.url));
const source = path.resolve(here, '../..');

function options() {
  const values = { python: 'python3', run: [], saved: [], differ: [] };
  const args = process.argv.slice(2);
  for (let i = 0; i < args.length; i++) {
    const name = args[i].replace(/^--/, '');
    const next = args[i + 1];
    const value = next === undefined || next.startsWith('--') ? '' : args[++i];
    if (Array.isArray(values[name])) values[name].push(value);
    else values[name] = value;
  }
  return values;
}

const sleep = (ms) => new Promise((resolve) => setTimeout(resolve, ms));
const log = (...parts) => console.log('[browser]', ...parts);

// --- The DevTools protocol -------------------------------------------------

class Session {
  constructor(socket, id) {
    this.socket = socket;
    this.id = id;
  }

  static async connect(url) {
    const socket = new WebSocket(url);
    await new Promise((resolve, reject) => {
      socket.onopen = resolve;
      socket.onerror = () => reject(new Error(`cannot connect to ${url}`));
    });
    socket.next = 1;
    socket.waiting = new Map();
    socket.listeners = [];
    socket.onmessage = (event) => {
      const message = JSON.parse(event.data);
      if (message.id && socket.waiting.has(message.id)) {
        const { resolve, reject } = socket.waiting.get(message.id);
        socket.waiting.delete(message.id);
        if (message.error) reject(new Error(`${message.error.message} ${message.error.data || ''}`));
        else resolve(message.result);
      } else if (message.method) {
        for (const listener of socket.listeners) listener(message);
      }
    };
    return new Session(socket, undefined);
  }

  send(method, params = {}, timeoutMs = 120 * 1000) {
    const id = this.socket.next++;
    const message = { id, method, params };
    if (this.id) message.sessionId = this.id;
    this.socket.send(JSON.stringify(message));
    return new Promise((resolve, reject) => {
      const timer = setTimeout(() => {
        this.socket.waiting.delete(id);
        reject(new Error(`no answer to ${method} ${JSON.stringify(params).slice(0, 200)}`));
      }, timeoutMs);
      this.socket.waiting.set(id, {
        resolve: (value) => { clearTimeout(timer); resolve(value); },
        reject: (error) => { clearTimeout(timer); reject(error); },
      });
    });
  }

  on(method, listener) {
    this.socket.listeners.push((message) => {
      if (message.method === method && message.sessionId === this.id) listener(message.params);
    });
  }

  async evaluate(expression) {
    const reply = await this.send('Runtime.evaluate', { expression, returnByValue: true, awaitPromise: true });
    if (reply.exceptionDetails) {
      throw new Error(`page: ${reply.exceptionDetails.exception?.description || reply.exceptionDetails.text}`);
    }
    return reply.result.value;
  }
}

// No window and no sound: the new headless mode, and the sound muted.
async function launch(chromium, profile) {
  mkdirSync(profile, { recursive: true });
  const browser = spawn(chromium, [
    '--headless=new', '--no-sandbox', '--no-first-run', '--no-default-browser-check',
    `--user-data-dir=${profile}`, '--remote-debugging-port=0',
    '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--mute-audio',
    '--disable-background-timer-throttling', '--disable-renderer-backgrounding',
    '--disable-backgrounding-occluded-windows', '--window-size=1280,1024',
    'about:blank',
  ], { stdio: ['ignore', 'ignore', 'pipe'] });
  let errors = '';
  browser.stderr.on('data', (chunk) => { errors = (errors + chunk).slice(-4000); });
  const portFile = path.join(profile, 'DevToolsActivePort');
  for (let i = 0; !existsSync(portFile); i++) {
    if (browser.exitCode !== null || i > 300) throw new Error(`Chromium did not start:\n${errors}`);
    await sleep(100);
  }
  const [port, socketPath] = (await fs.readFile(portFile, 'utf8')).trim().split('\n');
  const root = await Session.connect(`ws://127.0.0.1:${port}${socketPath}`);
  const { targetInfos } = await root.send('Target.getTargets');
  const page = targetInfos.find((target) => target.type === 'page');
  const { sessionId } = await root.send('Target.attachToTarget', { targetId: page.targetId, flatten: true });
  const session = new Session(root.socket, sessionId);
  await session.send('Page.enable');
  await session.send('Runtime.enable');
  session.on('Runtime.consoleAPICalled', (event) => {
    const text = event.args.map((arg) => arg.value ?? arg.description ?? '').join(' ');
    if (process.env.HOMM4_BROWSER_LOG || event.type === 'error' || event.type === 'warning' || /\[homm4\]/.test(text)) log('page:', text);
  });
  session.on('Runtime.exceptionThrown', (event) => {
    log('page exception:', event.exceptionDetails.exception?.description || event.exceptionDetails.text);
  });
  return { browser, session };
}

// --- The page ------------------------------------------------------------

async function waitFor(session, states, timeoutMs) {
  const until = Date.now() + timeoutMs;
  for (;;) {
    const now = await session.evaluate(
      'window.homm4 ? JSON.stringify({ state: homm4.state, status: homm4.status }) : null');
    const state = now ? JSON.parse(now) : { state: 'loading' };
    if (states.includes(state.state)) return state;
    if (state.state === 'failed') {
      throw new Error(`the page failed:\n${await session.evaluate(
        'document.getElementById("problem").textContent + "\\n" + homm4.output.slice(-30).join("\\n")')}`);
    }
    if (Date.now() > until) throw new Error(`the page is still ${state.state} after ${timeoutMs / 1000} s`);
    await sleep(250);
  }
}

// Every file under folder of the page's file system, as { path: Buffer }.
async function copyOut(session, folder) {
  const files = await session.evaluate(`(() => {
    const found = [];
    const walk = (dir) => {
      let names;
      try { names = Module.FS.readdir(dir); } catch (error) { return; }
      for (const name of names) {
        if (name === '.' || name === '..') continue;
        const at = dir + '/' + name;
        if (Module.FS.isDir(Module.FS.stat(at).mode)) walk(at); else found.push(at);
      }
    };
    walk(${JSON.stringify(folder)});
    return found;
  })()`);
  const result = {};
  for (const file of files) result[file.slice(folder.length + 1)] = await readFile(session, file);
  return result;
}

// A file of the page's file system, in pieces: the DevTools socket drops
// messages of more than a few megabytes.
async function readFile(session, file) {
  const size = await session.evaluate(`Module.FS.stat(${JSON.stringify(file)}).size`);
  const parts = [];
  const step = 1024 * 1024;
  for (let at = 0; at < size; at += step) {
    const base64 = await session.evaluate(`(() => {
      const stream = Module.FS.open(${JSON.stringify(file)}, 'r');
      const bytes = new Uint8Array(Math.min(${step}, ${size} - ${at}));
      Module.FS.read(stream, bytes, 0, bytes.length, ${at});
      Module.FS.close(stream);
      let text = '';
      for (let i = 0; i < bytes.length; i += 0x8000) {
        text += String.fromCharCode.apply(null, bytes.subarray(i, i + 0x8000));
      }
      return btoa(text);
    })()`);
    parts.push(Buffer.from(base64, 'base64'));
  }
  return Buffer.concat(parts);
}

// Files into the player's folder of the page, and from there into IndexedDB.
async function copyIn(session, folder, files) {
  for (const [name, bytes] of Object.entries(files)) {
    const file = `${folder}/${name}`;
    await session.evaluate(`Module.FS.mkdirTree(${JSON.stringify(path.posix.dirname(file))})`);
    const step = 512 * 1024;
    for (let at = 0; at < bytes.length || at === 0; at += step) {
      const piece = bytes.subarray(at, at + step).toString('base64');
      await session.evaluate(`(() => {
        const bytes = Uint8Array.from(atob('${piece}'), (letter) => letter.charCodeAt(0));
        const stream = Module.FS.open(${JSON.stringify(file)}, ${at === 0 ? "'w'" : "'a'"});
        Module.FS.write(stream, bytes, 0, bytes.length);
        Module.FS.close(stream);
      })()`);
      if (bytes.length === 0) break;
    }
  }
  const error = await session.evaluate(
    'new Promise((done) => Module.FS.syncfs(false, (error) => done(error ? String(error) : "")))');
  if (error) throw new Error(`the player folder: ${error}`);
}

async function filesOf(folder) {
  const files = {};
  for (const entry of await fs.readdir(folder, { recursive: true, withFileTypes: true })) {
    if (!entry.isFile()) continue;
    const file = path.join(entry.parentPath, entry.name);
    files[path.relative(folder, file).split(path.sep).join('/')] = await fs.readFile(file);
  }
  return files;
}

async function save(files, folder) {
  for (const [name, bytes] of Object.entries(files)) {
    const file = path.join(folder, name);
    await fs.mkdir(path.dirname(file), { recursive: true });
    await fs.writeFile(file, bytes);
  }
}

// The program's heap, and what was read and is kept of the installed game.
async function memory(session) {
  return JSON.parse(await session.evaluate(`JSON.stringify({
    heap: Math.round(HEAP8.length / 1048576),
    read: Math.round(Module.H4DATA.fetched / 1048576),
    kept: Math.round(Module.H4DATA.kept / 1048576) })`));
}

// --- Comparisons ---------------------------------------------------------

// How two 24-bit BMPs of one size differ: the number of pixels and their box.
function pixelDifference(first, second) {
  if (first.length !== second.length || first.length < 54) return { pixels: -1 };
  const width = first.readInt32LE(18);
  const height = first.readInt32LE(22);
  const stride = (width * 3 + 3) & ~3;
  let pixels = 0;
  const box = { left: width, top: height, right: -1, bottom: -1 };
  for (let row = 0; row < height; row++) {
    for (let x = 0; x < width; x++) {
      const at = 54 + row * stride + x * 3;
      if (first[at] !== second[at] || first[at + 1] !== second[at + 1] || first[at + 2] !== second[at + 2]) {
        const y = height - 1 - row;
        pixels++;
        box.left = Math.min(box.left, x);
        box.right = Math.max(box.right, x);
        box.top = Math.min(box.top, y);
        box.bottom = Math.max(box.bottom, y);
      }
    }
  }
  return { pixels, box };
}

// Compares the screenshots of a run with another build's and names each
// that differs.
async function compare(name, shots, referenceFolder) {
  if (!existsSync(referenceFolder)) {
    log(`${name}: no reference ${referenceFolder}`);
    return;
  }
  let same = 0;
  const names = (await fs.readdir(referenceFolder)).filter((file) => file.endsWith('.bmp')).sort();
  for (const file of names) {
    const reference = await fs.readFile(path.join(referenceFolder, file));
    const ours = shots[file];
    if (!ours) {
      log(`${name}: screenshot ${file} is missing`);
    } else if (Buffer.compare(reference, ours) === 0) {
      same++;
    } else {
      const { pixels, box } = pixelDifference(reference, ours);
      log(`${name}: screenshot ${file} differs from the reference: ${pixels} pixels` +
        (pixels > 0 ? ` in ${box.left},${box.top} to ${box.right},${box.bottom}` : ''));
    }
  }
  log(`${name}: ${same} of ${names.length} screenshots identical to the reference`);
}

// --- The runs --------------------------------------------------------------

async function replay(session, base, name, replayFile, work, option) {
  const paced = option.pace === name;
  const sound = option.sound === name;
  log(`${name}: ${path.basename(replayFile)}${paced ? ' at the host\'s pace' : ''}`);
  const started = Date.now();
  await session.send('Page.navigate',
    { url: `${base}/heroes4.html?replay=replays/${encodeURIComponent(path.basename(replayFile))}${paced ? '&pace' : ''}${sound ? '&sound' : ''}` });
  if (option.folder !== undefined) {
    // What <input webkitdirectory> gives when the player picks the folder of the installed game.
    await waitFor(session, ['ready'], 120 * 1000);
    const { root } = await session.send('DOM.getDocument');
    const { nodeId } = await session.send('DOM.querySelector', { nodeId: root.nodeId, selector: '#picker' });
    await session.send('DOM.setFileInputFiles', { nodeId, files: [path.resolve(option.data)] });
  }
  // A run that stands still is stopped, with the game's screen and the last lines of its output as evidence.
  const limit = Number(option.limit || 600) * 1000;
  let end;
  try {
    end = await waitFor(session, ['exited'], limit);
  } catch (error) {
    const stuck = path.join(work, name);
    await fs.mkdir(stuck, { recursive: true });
    await session.evaluate("Module.ccall('homm4_save_screen', null, ['string'], ['/stuck.bmp'])").catch(() => {});
    await fs.writeFile(path.join(stuck, 'stuck.bmp'), await readFile(session, '/stuck.bmp').catch(() => Buffer.alloc(0)));
    await save(await copyOut(session, '/shots').catch(() => ({})), path.join(stuck, 'shots'));
    await save(await copyOut(session, '/user').catch(() => ({})), path.join(stuck, 'user'));
    const state = await session.evaluate(`JSON.stringify({ waits: Module.H4DATA.waits, read: Module.H4DATA.fetched,
      output: homm4.output.slice(-15) })`).catch((problem) => String(problem));
    throw new Error(`${name}: ${error.message}\n${state}`);
  }
  const seconds = ((Date.now() - started) / 1000).toFixed(1);
  const used = await memory(session);
  log(`${name}: the game ended with status ${end.status} after ${seconds} s; the heap ${used.heap} MB, ` +
    `${used.read} MB of the installed game read, ${used.kept} MB of it kept`);
  const shots = await copyOut(session, '/shots');
  const user = await copyOut(session, '/user');
  await save(shots, path.join(work, name, 'shots'));
  await save(user, path.join(work, name, 'user'));
  const output = await session.evaluate('homm4.output.join("\\n")');
  await fs.mkdir(path.join(work, name), { recursive: true });
  await fs.writeFile(path.join(work, name, 'output.txt'), output + '\n');
  return { status: end.status, shots, user };
}

// The page as a player meets it: Start, then real pointer and keyboard
// events on the scaled canvas, with the game's screen read after each.
async function inputTest(session, base, work) {
  log('input: the page without a replay');
  const folder = path.join(work, 'input');
  await fs.mkdir(folder, { recursive: true });
  const started = Date.now();
  await session.send('Page.navigate', { url: `${base}/heroes4.html` });
  await waitFor(session, ['ready'], 120 * 1000);
  const mouse = (type, x, y) => session.send('Input.dispatchMouseEvent',
    { type, x, y, button: type === 'mouseMoved' ? 'none' : 'left', clickCount: type === 'mouseMoved' ? 0 : 1 });
  const click = async (x, y) => {
    await mouse('mouseMoved', x, y);
    await mouse('mousePressed', x, y);
    await sleep(100);
    await mouse('mouseReleased', x, y);
  };
  for (let i = 0; i < 100; i++) {
    if (await session.evaluate('!document.getElementById("start").hidden')) break;
    await sleep(100);
  }
  log(`input: the page offered Start after ${((Date.now() - started) / 1000).toFixed(1)} s`);
  const start = JSON.parse(await session.evaluate(
    'JSON.stringify(document.getElementById("start").getBoundingClientRect())'));
  const pressed = Date.now();
  await click(start.x + start.width / 2, start.y + start.height / 2);
  await waitFor(session, ['running'], 10 * 1000);
  const screen = async (name) => {
    await session.evaluate("Module.ccall('homm4_save_screen', null, ['string'], ['/input-screen.bmp'])");
    const bmp = await readFile(session, '/input-screen.bmp');
    await fs.writeFile(path.join(folder, `${name}.bmp`), bmp);
    const shot = await session.send('Page.captureScreenshot', { format: 'png' });
    await fs.writeFile(path.join(folder, `${name}-page.png`), Buffer.from(shot.data, 'base64'));
    return bmp;
  };
  // The size of the game's screen is known once the game has opened it.
  let size = null;
  for (let i = 0; i < 600 && !size; i++) {
    await sleep(100);
    const bmp = await session.evaluate(`(() => {
      try {
        Module.ccall('homm4_save_screen', null, ['string'], ['/input-screen.bmp']);
        const bytes = Module.FS.readFile('/input-screen.bmp');
        const view = new DataView(bytes.buffer, bytes.byteOffset);
        return bytes.length > 54 ? [view.getInt32(18, true), view.getInt32(22, true)] : null;
      } catch (error) { return null; }
    })()`);
    if (bmp) size = bmp;
  }
  if (!size) throw new Error('the game opened no screen');
  log(`input: the game's screen is ${size[0]}x${size[1]}, ${((Date.now() - pressed) / 1000).toFixed(1)} s after Start`);
  const canvas = JSON.parse(await session.evaluate(
    'JSON.stringify(document.getElementById("canvas").getBoundingClientRect())'));
  log(`input: the canvas is ${canvas.width}x${canvas.height} at ${canvas.x},${canvas.y}`);
  const at = (x, y) => [canvas.x + (x + 0.5) * canvas.width / size[0], canvas.y + (y + 0.5) * canvas.height / size[1]];
  const key = async (name, code) => {
    await session.send('Input.dispatchKeyEvent', { type: 'rawKeyDown', key: name, code: name, windowsVirtualKeyCode: code });
    await sleep(80);
    await session.send('Input.dispatchKeyEvent', { type: 'keyUp', key: name, code: name, windowsVirtualKeyCode: code });
  };
  // The logos and the film: Escape cuts each short.
  await sleep(2000);
  for (let i = 0; i < 3; i++) {
    await key('Escape', 27);
    await sleep(2500);
  }
  await sleep(3000);
  const menu = await screen('01-menu');
  log(`input: the main menu ${((Date.now() - pressed) / 1000).toFixed(1)} s after Start; ` +
    `${JSON.stringify(await memory(session))}`);
  // New Game opens its list; a click beside the list closes it.
  await click(...at(905 * size[0] / 1024, 110 * size[1] / 768));
  await sleep(2500);
  const list = await screen('02-new-game');
  await click(...at(300 * size[0] / 1024, 500 * size[1] / 768));
  await sleep(2500);
  const closed = await screen('03-closed');
  const opened = pixelDifference(menu, list).pixels;
  const back = pixelDifference(list, closed).pixels;
  const audio = await session.evaluate('Module.SDL3?.audioContext?.state ?? "none"');
  log(`input: the click on New Game changed ${opened} pixels, the click beside its list ${back}; ` +
    `the sound's AudioContext is ${audio}`);
  return opened > 5000 && back > 5000 && audio === 'running';
}

// The same tab as a player. Let the editor start, import a map from the
// computer, then issue normal keyboard commands and look at the result.
async function editorTest(session, base, work, data) {
  const shot = async (name) => {
    const { data } = await session.send('Page.captureScreenshot', { format: 'png' });
    await fs.writeFile(path.join(work, name + '.png'), Buffer.from(data, 'base64'));
    return data;
  };
  const key = async (key, code, number, modifiers = 0) => {
    const send = async (type, key, code, number, modifiers) => {
      await session.send('Input.dispatchKeyEvent', {
        type, key, code, windowsVirtualKeyCode: number, nativeVirtualKeyCode: number, modifiers,
      });
      await sleep(160);
    };
    if (modifiers & 1) await send('rawKeyDown', 'Alt', 'AltLeft', 18, 1);
    if (modifiers & 2) await send('rawKeyDown', 'Control', 'ControlLeft', 17, 2);
    await send('rawKeyDown', key, code, number, modifiers);
    await send('keyUp', key, code, number, modifiers);
    if (modifiers & 1) await send('keyUp', 'Alt', 'AltLeft', 18, 0);
    if (modifiers & 2) await send('keyUp', 'Control', 'ControlLeft', 17, 0);
  };
  const wait = async (expression, label) => {
    const until = Date.now() + 90000;
    while (!(await session.evaluate(expression))) {
      if (Date.now() > until) throw new Error('editor did not ' + label);
      await sleep(200);
    }
  };
  const start = async () => {
    await session.send('Page.navigate', { url: base + '/campaign_editor.html' });
    await waitFor(session, ['ready'], 120000);
    await wait('!document.getElementById("start").hidden', 'offer Start');
    log('editor: offered Start');
    await session.evaluate('document.getElementById("start").click()');
    await waitFor(session, ['running'], 30000);
    await wait('Module._homm4_page_editor_ready()', 'open its window');
    log('editor: opened window');
  };
  // The dialogs have the names and the numbers of the source.
  const header = await fs.readFile(path.join(source, 'include/editor/editor_ids.h'), 'utf8');
  const numbers = new Map([...header.matchAll(/(IDD_\w+) = (\d+)/g)].map(([, name, number]) => [name, number]));
  // The dialog that has to be in front now, or the page of its sheet; none for the main window.
  const expect = (name) => wait('Module._homm4_page_front_dialog() === ' + (name ? numbers.get(name) : 0),
    name ? 'open ' + name : 'go back to its window');
  // A page can go at any time. So the editor writes its settings and palettes after opening, saving and Customize, and
  // not only when it ends. The test takes the files away before each.
  const own = ['campaign_editor.settings', 'Data/current.aop'];
  const size = (name) => session.evaluate(`(() => {
    const { exists, object } = Module.FS.analyzePath(${JSON.stringify('/user/' + name)});
    return exists ? Module.FS.stat(${JSON.stringify('/user/' + name)}).size : 0;
  })()`);
  const written = async (after) => {
    for (const name of own)
      if (!(await size(name))) throw new Error(`editor did not write ${name} after ${after}`);
  };
  const forget = async () => {
    for (const name of own) await session.evaluate(`Module.FS.unlink(${JSON.stringify('/user/' + name)})`);
  };
  await start();
  for (const name of own) if (await size(name)) throw new Error('editor wrote ' + name + ' before it had to');
  await sleep(2500);
  log('editor: ' + await session.evaluate('document.title'));
  const empty = await shot('empty');
  const folder = path.join(data, (await fs.readdir(data)).find((name) => name.toLowerCase() === 'maps'));
  const filename = (await fs.readdir(folder)).find((name) => name.toLowerCase().endsWith('.h4c'));
  if (!filename) throw new Error('No installed scenario for the editor test');
  const inbox = '/tmp';
  await copyIn(session, inbox, { 'Test.h4c': await fs.readFile(path.join(folder, filename)) });
  log('editor: importing ' + filename);
  await session.evaluate('Module.ccall("homm4_page_file_chosen", null, ["string"], [' + JSON.stringify(inbox + '/Test.h4c') + '])');
  await wait('document.title.includes(" - Heroes IV Campaign Editor")', 'load a map');
  await sleep(1500);
  log('editor: ' + await session.evaluate('document.title'));
  await written('opening a map');
  const settings = await session.evaluate(`Module.FS.readFile('/user/${own[0]}', { encoding: 'utf8' })`);
  if (!/^file1=.*Test\.h4c$/m.test(settings)) throw new Error('editor forgot the file it opened:\n' + settings);
  await forget();
  const click = async (x, y) => {
    for (const type of ['mouseMoved', 'mousePressed', 'mouseReleased']) {
      await session.send('Input.dispatchMouseEvent', { type, x, y, button: type === 'mouseMoved' ? 'none' : 'left',
        buttons: type === 'mousePressed' ? 1 : 0, clickCount: type === 'mouseMoved' ? 0 : 1 });
      await sleep(220);
    }
  };
  const canvas = await session.evaluate('document.getElementById("canvas").getBoundingClientRect().toJSON()');
  const map = await shot('map');
  // Sample the map only. A title, a blinking caret or a working overview
  // used to conceal a black view until the first grid command.
  const sample = async (image) => session.evaluate(`(async () => {
    const bytes = Uint8Array.from(atob('${image}'), c => c.charCodeAt(0));
    const bmp = await createImageBitmap(new Blob([bytes], { type: 'image/png' }));
    const context = new OffscreenCanvas(160, 110).getContext('2d');
    context.drawImage(bmp, 0, 0, 160, 110);
    bmp.close();
    const data = context.getImageData(2, 14, 118, 86).data;
    const pixels = [];
    for (let i = 0; i < data.length; i += 4)
      pixels.push((data[i] << 16) | (data[i + 1] << 8) | data[i + 2]);
    return pixels;
  })()`);
  const drawn = await sample(map);
  if (new Set(drawn).size < 100) throw new Error('editor did not draw the initial map');
  const changes = (left, right) => left.filter((color, i) => color !== right[i]).length;
  await key('Enter', 'Enter', 13, 1);
  await expect('IDD_MAP_PROPERTIES_GENERAL');
  const properties = await shot('properties');
  // Click on the Win / Loss tab. The browser reserves Ctrl+Tab.
  await click(canvas.x + canvas.width / 2 - 150, canvas.y + canvas.height / 2 - 230);
  await expect('IDD_MAP_PROPERTIES_WINLOSS');
  const objectives = await shot('objectives');
  const general = await sample(properties);
  if (changes(drawn, general) < 500 || changes(general, await sample(objectives)) < 100)
    throw new Error('editor did not switch map properties pages');
  // Heroes, the last tab of the first row.
  await click(canvas.x + canvas.width / 2 + 172, canvas.y + canvas.height / 2 - 230);
  await expect('IDD_MAP_PROPERTIES_ALLOWED');
  const restrictions = await shot('restrictions');
  if (changes(await sample(objectives), await sample(restrictions)) < 100)
    throw new Error('editor did not open the allowed heroes page');
  await key('Escape', 'Escape', 27);
  await expect();
  await key('g', 'KeyG', 71, 2);
  await sleep(1200);
  const grid = await shot('grid');
  if (map === empty || changes(drawn, await sample(grid)) < 500) throw new Error('editor map did not change');
  const dirty = 'document.title.includes(" * - ")';
  // A site's installed maps vary. Try a few tiles to find one that takes
  // dry grass. Painting the same ground twice makes no undo entry.
  for (const [x, y] of [[320, 300], [400, 180], [150, 500], [260, 440], [96, 120]]) {
    await click(canvas.x + x, canvas.y + y);
    if (await session.evaluate(dirty)) break;
  }
  await shot('paint');
  if (!(await session.evaluate(dirty))) throw new Error('editor did not mark the painted map as changed');
  await key('z', 'KeyZ', 90, 2);
  await wait('!' + dirty, 'undo the stroke');
  await key('y', 'KeyY', 89, 2);
  await wait(dirty, 'redo the stroke');
  await key('s', 'KeyS', 83, 2);
  await wait('!' + dirty, 'save the imported file');
  const saved = await session.evaluate(`(() => {
    const fs = Module.FS;
    const directory = fs.readdir('/user').find(name => name.toLowerCase() === 'maps');
    const folder = '/user/' + directory;
    const name = fs.readdir(folder).find(name => name.toLowerCase() === 'test.h4c');
    const bytes = fs.readFile(folder + '/' + name);
    return [String.fromCharCode(...bytes.slice(0, 10)), bytes[10], bytes.length, bytes[14], bytes[24]];
  })()`);
  if (saved[0] !== 'H4CAMPAIGN' || saved[1] !== 22 || saved[2] <= 20)
    throw new Error('editor saved an invalid campaign');
  if (saved[3] === 0 && saved[4] !== 11) throw new Error('editor changed the scenario gzip header');
  await written('saving a map');
  const palettes = await size(own[1]);
  await forget();
  log('editor: painted a stroke, undid it, redid it and saved ' + saved[2] + ' bytes');
  // The leftmost toolbar button creates a new document.
  await click(canvas.x + 18, canvas.y + 42);
  await expect('IDD_NEW_CAMPAIGN');
  await sleep(1000);
  const dialog = await shot('new');
  if (dialog === grid) throw new Error('editor did not open the New dialog');
  const title = await session.evaluate('document.title');
  await key('Enter', 'Enter', 13);
  await sleep(1800);
  await shot('new-map');
  if (title === await session.evaluate('document.title')) throw new Error('editor did not create a new scenario');
  // The new map is flat and empty. Pick the first town on the right,
  // put it in the middle, open Properties and undo the placement.
  await click(canvas.x + canvas.width - 206, canvas.y + 710);
  await click(canvas.x + 450, canvas.y + 380);
  await wait(dirty, 'place a town');
  const town = await sample(await shot('town'));
  await key('Enter', 'Enter', 13);
  await expect('IDD_TOWN_PROPERTIES');
  const page = await sample(await shot('town-properties'));
  if (changes(town, page) < 500) throw new Error('editor did not open the town properties');
  // Enable the custom garrison, select its first slot and pick Hero
  // from the two commands under New. Escape goes back one sheet at a time.
  const townClick = (dx, dy) => click(canvas.x + canvas.width / 2 + dx, canvas.y + canvas.height / 2 + dy);
  await townClick(-192, -63);
  await townClick(-145, -38);
  await townClick(-112, 88);
  await shot('new-stack');
  await townClick(-85, 125);
  await expect('IDD_HERO_PROPERTIES');
  await sleep(500);
  const hero = await sample(await shot('hero'));
  if (changes(page, hero) < 500) throw new Error('editor did not open the hero properties');
  await key('Escape', 'Escape', 27);
  await expect('IDD_TOWN_PROPERTIES');
  const back = await sample(await shot('back-to-town'));
  if (changes(hero, back) < 500 || changes(page, back) > changes(page, hero) / 2)
    throw new Error('cancelling the hero did not return to the town');
  // The tabs: General, Buildings, Skills, Events, AI Properties, Spells.
  await townClick(-142, -213);
  await expect('IDD_TOWN_BUILDINGS');
  await townClick(-212, -174);
  const buildings = await sample(await shot('buildings'));
  await townClick(-84, -213);
  await expect('IDD_TOWN_SKILLS');
  await townClick(-190, -149);
  const school = await sample(await shot('school'));
  await townClick(108, -213);
  await expect('IDD_TOWN_SPELLS');
  const guild = await sample(await shot('guild'));
  if (changes(back, buildings) < 100 || changes(buildings, school) < 100 || changes(school, guild) < 100)
    throw new Error('town buildings, school or mage guild page did not open');
  await key('Escape', 'Escape', 27);
  await expect();
  await key('z', 'KeyZ', 90, 2);
  await wait('!' + dirty, 'undo town placement');
  log('editor: opened map properties, edited a town with its buildings, school, spells and garrison hero, cancelled and undid the placement');
  log('editor: opened a campaign, drew its grid and created a map');
  // Customize, the last line of the Tools menu, with its Object Palettes in front.
  await click(canvas.x + 146, canvas.y + 13);
  await sleep(300);
  await shot('tools-menu');
  await click(canvas.x + 164, canvas.y + 198);
  await expect('IDD_OBJECT_PALETTES');
  await shot('customize');
  // Delete the first group of palettes. The file is shorter then, and the page has it again when it is loaded anew.
  const sheetClick = (dx, dy) => click(canvas.x + canvas.width / 2 + dx, canvas.y + canvas.height / 2 + dy);
  await sheetClick(-152, -85);
  await sheetClick(98, 218);
  await expect();
  await written('Customize');
  const shorter = await size(own[1]);
  if (shorter >= palettes) throw new Error('editor did not write the palettes that the player changed');
  await sleep(1000);
  await start();
  if (await size(own[1]) !== shorter || !(await size(own[0])))
    throw new Error('the page lost what the editor wrote');
  await sleep(1000);
  await shot('again');
  log(`editor: wrote its settings and palettes after opening, saving and Customize (${palettes} and ${shorter} bytes), ` +
    'and found them after a reload');
}

async function main() {
  const option = options();
  if (!option.data || !existsSync(option.data)) {
    console.log('skipped: HOMM4_DATA does not name an installed game');
    return 0;
  }
  if (!option.chromium || !existsSync(option.chromium)) {
    console.log('skipped: no Chromium (HOMM4_CHROMIUM)');
    return 0;
  }
  const work = path.resolve(option.work);
  rmSync(work, { recursive: true, force: true });
  const site = path.join(work, 'site');
  mkdirSync(path.join(site, 'replays'), { recursive: true });
  let download = 0;
  const program = option.editor !== undefined ? 'campaign_editor' : 'heroes4';
  for (const name of ['html', 'js', 'wasm'].map((suffix) => program + '.' + suffix)) {
    symlinkSync(path.resolve(option.page, name), path.join(site, name));
    download += (await fs.stat(path.join(site, name))).size;
  }
  log(`the page, its script and the program: ${(download / 1048576).toFixed(1)} MB`);
  const runs = option.run.map((run) => {
    const at = run.indexOf('=');
    return { name: run.slice(0, at), file: path.resolve(run.slice(at + 1)) };
  });
  for (const { file } of runs) {
    const link = path.join(site, 'replays', path.basename(file));
    if (!existsSync(link)) symlinkSync(file, link);
  }
  // With --folder the page gets no packaged data, and each run chooses the installation as the player would.
  if (option.folder === undefined) {
    const packaged = spawnSync(option.python, [path.join(source, 'tools/package_web_data.py'),
      '--game-data', option.data, '--output', site, '--link'], { stdio: 'inherit' });
    if (packaged.status !== 0) throw new Error('tools/package_web_data.py failed');
  }

  const server = await serve(site);
  const base = `http://127.0.0.1:${server.address().port}`;
  const { browser, session } = await launch(option.chromium, path.join(work, 'profile'));
  const failures = [];
  try {
    if (option.editor !== undefined) await editorTest(session, base, work, option.data);
    if (option.user) {
      await session.send('Page.navigate', { url: `${base}/heroes4.html` });
      await waitFor(session, ['ready'], 120 * 1000);
      const files = await filesOf(path.resolve(option.user));
      await copyIn(session, '/user', files);
      log(`the player's folder got ${Object.keys(files).join(', ')}`);
    }
    for (const { name, file } of runs) {
      const run = await replay(session, base, name, file, work, option);
      if (run.status !== 0) failures.push(`${name} ended with status ${run.status}`);
      for (const [, file] of option.saved.map((entry) => entry.split('=')).filter(([run]) => run === name)) {
        const found = Object.keys(run.user).find((written) => written.toLowerCase() === file.toLowerCase());
        log(`${name}: the player's folder ${found ? 'has' : 'DOES NOT HAVE'} ${file}`);
        if (!found) failures.push(`${name} left no ${file} in the player's folder`);
      }
      for (const [, shots] of option.differ.map((entry) => entry.split('=')).filter(([run]) => run === name)) {
        const [first, second] = shots.split(',').map((shot) => run.shots[`${shot}.bmp`]);
        const pixels = first && second ? pixelDifference(first, second).pixels : 0;
        log(`${name}: the screenshots ${shots} differ in ${pixels} pixels`);
        if (pixels < 100000) failures.push(`${name}: the screen did not change from ${shots.replace(',', ' to ')}`);
      }
      if (option.reference) await compare(name, run.shots, path.join(option.reference, name, 'shots'));
    }
    if (option.input !== undefined && !await inputTest(session, base, work)) {
      failures.push('input: the game did not answer the pointer, or its sound did not start');
    }
  } finally {
    browser.kill();
    server.close();
  }
  if (failures.length) {
    console.log(`FAILED:\n  ${failures.join('\n  ')}`);
    return 1;
  }
  log('passed');
  return 0;
}

main().then((status) => process.exit(status), (error) => {
  console.error(error);
  process.exit(1);
});
