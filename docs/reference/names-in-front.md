# The number of names in front

A few functions are the original's only for some counts of the names that are declared in front of them. The original had some
count. Most names of our headers are ours, so our count is another one, and nothing in a source can say the right number. So it is
told to the compiler, by a table, as [the exact link](exact-link.md) tells LINK what only chance decided:

- **The source has every name that it should have.** A number keeps its name, a header its include, also when a function falls for it.
- **The count goes into the table**, `config/exact/names-in-front.tsv`. The campaign editor has one of its own,
  `config/exact/editor/names-in-front.tsv`: a source that both programs compile has another count in each.

A row says nothing about the original's headers, and it is no finding. It goes away when the names in front are found.

## The command

```sh
homm4 build                              # first, so that the scores are those of the source
homm4 names-in-front --write             # the table made again
homm4 names-in-front                     # is each row right, and needed? rc 1 if not
homm4 names-in-front map_renderer        # which numbers give each function of the unit its code
homm4 --image editor names-in-front --write
```

`--write` takes the units with a function below 100 and those that have a row, compiles each with 0 to 63 names more, half a minute for a
large one, and compares every function with the original. A unit gets a row if some of its functions need another number than 0 and
one number is right for all functions of the unit. If several are, it takes the middle of the longest run, which still fits when a header
gets a few names more. Then it builds the units whose number changed. With names of units it makes only their rows again.

It also says what it cannot do:

- **with no number the original's**: something else is wrong with the function;
- **no number fits all of its functions**: two functions of the unit want different numbers, so names are missing or too many between them,
  and that is a question to the source. `homm4 names-in-front UNIT` shows what each one allows.

| Column | |
| --- | --- |
| `unit` | the source |
| `names` | so many names more the compiler counts in front of it |
| `fits` | all numbers from 0 to 63 with which every function of the unit is the original's |
| `turns` | the functions that are not the original's without it |

`homm4 build --fast` says for a unit with a row how many functions are exact only by it, and the end of a full build and
[the scores](../scores.md) have the sum. Run `--write` again when the build shows a function that fell in a unit with a row, or
in one that got names in front.

## What is told, and how

The first pass of the compiler, C1XX.DLL, gives every name a number, in the order in which it meets them. The second pass finds a variable
through one of 64 lists by that number, and the order of the lists decides which of two equal loads or registers comes first
([the counters](../vc6/counters.md)). A unit with a row is compiled by a copy of the compiler, `build/told/COMPILER/NUMBER/`, in which
C1XX.DLL counts from a later number:

| The unit | What the copy has otherwise |
| --- | --- |
| without a precompiled header | one number in its data: the first name gets 21 + N and not 21 |
| with one | the pass takes its whole state out of the `.pch`, the count too. Behind that it calls 25 bytes of ours, in the empty end of its code, which add N |

So the count is that of a source with N names more directly behind `precompiled.h`, or in front of its first include if it reads no
precompiled header. Nothing else is told: no name is declared, no memory is taken and no line moves. That is why the order of the
functions and of the type information stays as it is, and with it the tables of the exact link.

Two checks of 30 December 2026 say that this is the same as real names. When the last names went into the source, five functions fell. For
each of their units 0 to 63 lines `int const` were put behind the first include, and exactly the same numbers were right as with the
copy of the compiler. And in 22 trials on `dialog_garrison`, `mana_leech` and `dialog_caravan_view`, which turn often, as many `typedef`s
directly behind the first include gave the same functions as the number. But `typedef`s take memory, and in five of six units they put 32
to 144 sections of the object at another place. The copy moved none.

The place counts, too. In `editor_adventure_map` no number of names behind the last include is right for both `read` 0x0054fdd0 and
`import_text` 0x0054be90. In front of everything 55, 60, 61 and 63 are.

[`homm4.core.names_in_front`](../../scripts/homm4/core/names_in_front.py) makes the copy. It knows one file, C1XX.DLL 12.00.8964 of
Service Pack 5, which compiled all sources of both programs but some libraries, and refuses any other. The tools of `homm4 vc6` watch the
same copy when they compile such a unit, so what they say is about the object of the build.

What is told is only the count for the unit as a whole. The debug build of `homm4 sema shape` and the compiler of
[the second target](../matching/second-target.md) are not told anything.

## In the source branch

[The exact build](../tooling/clean-source.md#the-exact-build) has the same table and makes the same copy with the same file. The usual build has
neither, so there the functions of the column `turns` are compiled a little differently. In each of the five of 30 December 2026 two loads
that stand side by side change places, and that is all. The engine and New World need not be exact and have only the names.
