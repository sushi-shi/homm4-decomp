# Archives

[File formats](README.md) | [Maps and campaigns](maps.md) | [Saved games](saved-games.md)

A file `*.h4r` holds many small ones. The game reads and writes it with `t_resource_file_dir` in
[resource_file_dir.cpp](../../src/game/resource_file_dir.cpp):

    header       "H4R", version 5, offset of the directory
    directory    number of members; for each: offset, packed size, unpacked size, time, name, folder, alias, method
    members      gzip (method 3) or as they are (method 1)
    gaps         bytes that nothing names

A packed member is what zlib 1.1.3 makes at its default level, behind a gzip header without name and time. Saved games, maps and
campaigns are packed in the same way.

## The order of the file

A new archive has the directory first and then the members in the order of the directory. A changed one does not:
`t_resource_file_dir::allocate` puts a member, or the directory, into the first gap that is large enough, and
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

What is different in them stands in [What the archives still remember](../old-members.md).

### A member with a wrong time

`adv_object.rocks.Grass.20.h4d` in `heroes4.h4r` has the time 27 July 2018. All other members of that archive are older than June
2002, and those beside it are of 27 November 2001. Nobody changed it later: a disc of the first game from July 2002 has the
same member with the same time. So a clock was wrong.
