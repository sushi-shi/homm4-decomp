# Files read whole

Most of the cleanup went kind by kind: a search finds the places, and each place is read. This review goes the other way. One
person reads a file from the first line to the last, together with its header, and judges every function as one of its authors
would: could we have written this in 2002? It finds what no search knows, such as a helper written out by hand, a name that
says more than the code does, or a comment that the code contradicts.

```sh
homm4 debt --unread        # the files that nobody has read whole yet, and how many are done
```

**The review has not begun.** Until 25 December 2026 all but 20 files were read for their names and comments alone, 180 sources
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
| `t_adventure_frame_listener`, the four empty functions | The Mac version has them between `on_frame_closed` and `stop_listening`, as `on_armies_changed`, `on_materials_changed`, `on_towns_changed`, `close_dialog`. Windows folds them, so its order says nothing | The debug map lacks the class and `homm4 order` finds no difference: only the Mac version speaks for the move |
| `t_ai_combat_data_cache::generate_attack_angles` | The point `start` is never used, and two whole numbers beside it hold what it should | With `start.row` and `start.column` in the loops 98.42 |

## Errors of the original

They stay in the code under a comment that starts `Retail bug:`. Only what a player can notice goes on
[the page for players](../research/dead-code.md) too.
