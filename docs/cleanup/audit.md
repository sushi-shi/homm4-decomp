# What we took over from the Heroes III decompilation

The [Heroes III decompilation](https://github.com/sushi-shi/homm3-decomp) is older, and it has written down what it learned
about keeping such a source clean. On 25 December 2026 we went through its pages, commands and rules one by one and asked
three things: does the rule apply here, do we keep it, and how many places are open. This page is the result. The numbers are
those of the day; the command beside a number gives the present one.

## Open

| Rule | How much is open | See |
| --- | --- | --- |
| Every name of ours says what speaks for it | 10,848 of 22,056 names are ours, 956 of them functions. They are listed, without a proof for each | `homm4 name-review` |
| A proven name is used everywhere | 2: `k_text_cancel` and `g_text` | `homm4 debt --sites "proven name"` |
| No scores in comments | 2, in one paragraph of evidence in `adventure_frame.cpp` | `homm4 debt --sites "score in a comment"` |
| `SIZE(type, bytes)` for a class whose size the executable proves | none of 1,765 classes yet, in work; Heroes III has 341 | |
| The whole release of a library | 26 of the 104 files of zlib 1.1.3 | [vendor](../../vendor/README.md) |
| A comment at the top of a file | 13 of 785 headers and 570 of 643 sources have none | |
| One form: the order of includes, names in one column, `DATA` above or beside | both forms occur; most follow one | [code-form.md](code-form.md) |
| A page for each command | `claims`, `model`, `normalize`, `report` have none | |

Nobody changes the order of includes for its look alone. It can move code, and an exact function is worth more.

## Done

| Rule | How it stands | See |
| --- | --- | --- |
| Each warning of clang has a verdict | 126 places read, and none was a mistake of ours. The game has some, each with a remark | [compiler-warnings.md](compiler-warnings.md) |
| A local that nobody reads says so | `Dead in retail (never read)`, or a word on what the statement is for | [compiler-warnings.md](compiler-warnings.md) |
| An argument that nearly every call repeats is a default | 43 parameters of 36 functions; 3,280 calls became shorter | [default-arguments.md](default-arguments.md) |
| `bool` by the decorated name, `true` and `false` for it | nothing open | [boolean-types.md](boolean-types.md) |
| No number where the type is an enum | nothing open | [enums-constants.md](enums-constants.md) |
| A bare number gets the name of its quantity | nothing open; 2,469 are right as numbers, by a rule or with a reason | [enums-constants.md](enums-constants.md) |
| No names without a meaning, `ELEMENTS_OF` for the length of an array | nothing open | |
| Long conditions, deep nesting and limits are read once | 116 places. None changed its form, because the debug build or the code speaks for it | |
| No C casts, and a reason for each unusual one | nothing open | [casts.md](casts.md) |
| `goto`, comma, assignment in a condition: only with a reason | nothing open | [control-flow.md](control-flow.md) |
| Members are named by what reads them | 145 are kept with a reason, because nothing reads them | [members.md](members.md) |
| Nothing written out that the compiler writes itself | nothing open | `homm4 debt` |
| Headers compile alone and include what they use | 46 includes cut. What seems unused and stays is proven or needed | |
| `__LINE__` has the number of the original | 25 places, by `#line` | [code-form.md](code-form.md) |
| One word for one thing | the debug build and the debug map, not ten names for them | [naming.md](../matching/naming.md) |
| Comment, claim, definition, in this order; 100 columns; evidence in its own paragraph | nothing open | `homm4 claim-comments` |
| Each function of the debug build that we lack has a verdict | 412 rows | `config/inlines` |
| Each function of ours without an address has a witness or a reason | 386 of 12,915 have neither an address nor a name in the debug build. 10 of them were superfluous names of ours, and so were 4 second forms of functions that the debug build has once. The others are new in Complete, most with the reason as a note | `config/inlines/game.tsv` |
| Two enums with equal words are one, or there is a reason for two | the debug build names both of a pair, but for three with a reason | `homm4 debt --sites "same enum twice"` |
| Libraries come with their own headers, and changes are patches | Bink, Miles, zlib; DirectX 8.0 from its SDK | [vendor](../../vendor/README.md) |
| A project for Visual C++ 6 | `src/heroes4.dsw`. Its flags agree with ours; it has not been opened in the IDE yet | `homm4 projects` |
| One page for players on errors and cut features | read in code and tables, hardly tried in the running game | [dead-code.md](../research/dead-code.md) |
| One page on what comes from Heroes II | 22 functions, 8 KB of common code | [ancestry.md](../research/ancestry.md) |
| One page on fixed limits | sizes of lists, and what a saved game cuts | [engine-limits.md](../engine-limits.md) |

## Does not apply

- **`NULL` for null pointers.** The asserts of the debug build compare with 0, and none has `NULL`:
  [null-constants.md](null-constants.md).
- **`g_` and `s_` in front of variables.** The debug map proves 116 of the 122 names without a prefix.
- **A list of accepted tricks.** We accept none: a function that is exact only with one counts as not solved.
- **Line numbers of another build.** The debug map has none, and the Mac program has no symbols.
- **The commands for several branches** (`ripple`, `land`, `clean`). There is one branch.

## What the comparison found in the game

Three checks that Heroes III does not have came out of this, and each found errors of the game: divisions of whole numbers
whose fraction is lost, comparisons with NaN, and calls that reach another function than their name says. The computer
does not wear shields, does not exchange an artifact for a better one, and has no random part in what it does in combat, all
because of one of the three. [compiler-warnings.md](compiler-warnings.md) has the places.

One error of the debug build is gone in Complete: the action of a script that raises the defense of a hero raised the
attack.
