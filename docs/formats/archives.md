# Archives, there and back

An archive `.h4r` can be taken apart and put together again without a change: `unpack` and `pack` of `homm4-oracle` give all nine
archives of GOG Complete 3.0 back byte for byte, 982,066,384 bytes. Two things make that possible: the packed bytes can be made
again, and the order of the file is kept.

    header       "H4R", version 5, offset of the directory
    directory    number of members; for each: offset, packed size, unpacked size, time, name, folder, alias, method
    members      gzip (method 3) or as they are (method 1)
    gaps         bytes that nothing names

The readers and writers of the game are `t_resource_file_dir` 0x00801450 and 0x00801c00, in Rust `tools/homm4-h4r`.

## Packing

Every packed member is what zlib 1.1.3 makes at its default level: level 6, a window of 32 KB, `DEF_MEM_LEVEL` 8, the default
strategy. In front stands a header without name and time, `1F 8B 08 00 00 00 00 00 00 0B`. That is what the game's own
`t_deflate_filter` 0x00639cc0 writes, with which it packs saved games. `Packer` in `homm4-h4r` does the same.

Packed again and compared, `homm4-oracle repack`:

| | streams | the same |
| --- | ---: | ---: |
| packed members of the nine archives | 20,636 | 20,636 |
| maps in the campaigns inside of them | 103 | 103 |
| maps of `maps/*.h4c`, `maps/Contest Maps/*.h4c` | 105 | 105 |
| `high_scores.dat`, `default.pbg` | 2 | 2 |
| saved games written by the game | 24 | 24 |

So the tools that made the archives and the campaign editor pack as the game does, and an unchanged part of a file keeps its
packed bytes. The present zlib, 1.3.2, still gives the same streams with these settings.

## The order of the file

A new archive has the directory first and then the members in the order of the directory. A changed one does not:
`t_resource_file_dir::allocate` 0x00801b00 puts a member, or the directory, into the first gap that is large enough, and
nothing is moved or cleared. What was written last therefore often stands at the end, and the old bytes stay where they were.
In `heroes4.h4r` the members behind the others, out of the order of the directory, are mostly of 6 and 7 March 2002.

| archive | directory | stretches of members | gaps | bytes in gaps |
| --- | --- | ---: | ---: | ---: |
| `heroes4.h4r` | first | 20 | 0 | 0 |
| `movies.h4r` | first | 2 | 0 | 0 |
| `music.h4r` | first | 3 | 0 | 0 |
| `storm_override.h4r`, `x2.h4r` | first | 3 | 0 | 0 |
| `storm.h4r` | in between | 8 | 6 | 527,881 |
| `text.h4r` | in between | 11 | 5 | 63,298 |
| `updates.h4r` | near the end | 14 | 3 | 18,672 |
| `x2_override.h4r` | last | 5 | 2 | 306,379 |

The rule can be followed in `x2_override.h4r`. Its first gap holds the directory as it was before the last change. In it the text
of the credits has 2,091 bytes; the new one has 2,233 and did not fit where the old one stood, so it went behind the last
member. The new directory has 304,294 bytes, 6 more than the old one, so it went behind the credits.

But the rule needs the archive as it was before each change, and only the last one of that is left. The order and the gaps
are therefore kept as data. Five archives have no gaps and the directory in front, although their members do not stand in
its order. A tool must have closed the gaps and kept the order; how it did that is not known.

### What stands in the gaps

- `storm.h4r`: four older directories, two older sounds, and the second half of a third.
- `text.h4r`: an older directory, four older texts and tables, and the ends of two more.
- `updates.h4r`: an older picture, and the ends of two directories.
- `x2_override.h4r`: a directory with 2,121 members and the older credits, whole.

What is different in them stands in [What the archives still remember](../research/old-members.md).

### A member with a wrong time

`adv_object.rocks.Grass.20.h4d` in `heroes4.h4r` has the time 27 July 2018. All other members of that archive are older than June
2002, and those beside it are of 27 November 2001. Nobody changed it later: a disc of the first game from July 2002 has the
same member with the same time. So a clock was wrong.

## A folder for an archive

    homm4-oracle unpack DATA/text.h4r text          a new folder with a file for each member
    homm4-oracle pack text New.h4r                  a new archive; it does not write over an old one
    homm4-oracle repack DATA MAPS                   packs everything again and compares, writes nothing

`archive.txt` in the folder has a line for each member in the order of the directory, with tabs between the words. Behind an
empty line stands the order of the file, if it is not that of a new archive:

    H4R     5
    gzip    layers.button.buy.h4d   1015437315      M:\Assets\layers\button\
    alias   layers.buy_button.h4d   1015437315              layers.button.buy.h4d   6335

    directory
    members 0       1
    gap     1402

- `gzip` or `stored`: name, time of the source file in seconds since 1970, its folder. The bytes are in the file with that name.
- `alias`: also the member that it stands for, and a size that the game does not use: 0, or that of the member when the alias
  was made.
- `members`: from the first number to the last, counted from 0 in the directory. Aliases between them have no bytes.
- `gap`: as many bytes from the file `gaps`.

To change an archive, change the files, add lines, and delete the lines behind the empty line together with it: then `pack`
makes a new archive without gaps. A member that has no place in the order, or two, is an error.
