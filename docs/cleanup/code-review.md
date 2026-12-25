# Files read whole

Most of the cleanup went kind by kind: a search finds the places, and each place is read. This review goes the other way. One
person reads a file from the first line to the last, together with its header, and judges every function as one of its authors
would: could we have written this in 2002? It finds what no search knows, such as a helper written out by hand, a name that
says more than the code does, or a comment that the code contradicts.

```sh
homm4 debt --unread        # the files that nobody has read whole yet, and how many are done
```

**The review has begun.** The first files were read whole on 25 December 2026; `homm4 debt --unread` ends with the number that is done
today. Before that, all but 20 files were read for their names and comments alone, 180 sources
for their style, and nearly all functions that differ from the debug build beside the inline functions of the game. None of these
gave a verdict on the function as source.

## How a file is read

What to look for, and the verdicts, stand in the [era-review](../../.agents/skills/era-review/SKILL.md) skill. The debug build
decides first: 10,182 of 12,912 functions have its size and all its calls at the same places, so their statements are right, and
what is left to judge is names, constants and comments. The others get the full look.

- [config/reviews/files.tsv](../../config/reviews/files.tsv) has a row for each file that was read: its functions, how many
  changed, and in a few words what is left. A file gets its row only when all of it was read.
- A verdict other than "natural" stands with its reason beside the function in `config/inlines/read`
  (`homm4 sema inlines FUNCTION --read --note "..."`).
- What stays open, and why, goes into the table below.

## Findings not applied

| Function | Finding | Why it stays |
| --- | --- | --- |
| `0x00406f00` `t_abstract_adventure_map::stamp_object_image` | `other_object_pos` stands in front of the loop; the debug build declares it inside, with its value | so the function agrees with the debug build in every call, but in the game it costs 9 to 23 tuples too many and falls to 91.87. Without the braces round its nested loops one tuple is still too many. What makes the difference is not found |

## Errors of the original

They stay in the code under a comment that starts `Retail bug:`. Only what a player can notice goes on
[the page for players](../research/dead-code.md) too.
