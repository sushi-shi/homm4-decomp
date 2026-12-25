# What we took over from the Heroes III decompilation

The [Heroes III decompilation](https://github.com/sushi-shi/homm3-decomp) is older, and it has written down what it learned about
keeping such a source clean. On 25 December 2026 we went through its pages, its commands, its rules and the history of its
cleanup, and asked three things: does the rule apply here, do we keep it, and how many places are open. This page is the
list of tasks that came of it.

**Of 53 tasks, 40 are done, 10 half done and 3 open.** The numbers are those of the day. The last column has the command or the
page that gives the present one.

## Open

| Task | What is missing | Present number |
| --- | --- | --- |
| Every file is read whole, line by line, and each function judged | not begun: 643 sources and 792 headers. Heroes III did it for its whole source. Here the files were read for one thing at a time: names, style, inline functions | `homm4 debt --unread`, [code-review.md](code-review.md) |
| Every function is looked at as one of its authors: would they have written this? | the [skill](../../.agents/skills/era-review/SKILL.md) is there, no file has been through it. It goes together with the reading above | the same |
| Long functions and tables say what they do | 166 of 394 functions of 60 lines or more have no comment, and 83 of 101 tables of numbers; four drawings in all | a part of the reading above |

## Half done

| Task | How far | Present number |
| --- | --- | --- |
| Every name of ours says what speaks for it | 10,860 of 22,100 names are ours, 946 of them functions. All are listed, 2,337 of them with a hint, but no name has its own proof beside it | `homm4 name-review`, [name-review.md](name-review.md) |
| A proven name is used everywhere | one is left: `g_text` | `homm4 debt --sites "proven name"` |
| No scores and no attempts in comments | 3, two of them in one paragraph of evidence | `homm4 debt --sites "score in a comment"` |
| Classes have the size that the executable proves: `// SIZE(t_x, 0x10)` | 1,054 of 1,519 have the mark. Nothing that we know proves the others; 59 of them are empty | `homm4 sizes` |
| Written-out helpers become calls | 10,182 of 12,912 functions have every call of the debug build, so none is lost in them. Of the other 2,730 all but 39 were read beside the inline functions of the game | `homm4 inlines --progress` |
| Tricks that steer the compiler are flagged and listed | all that are known; `homm4 debt` counts them as `flagged` and names a flag without a row. Braces and a closing `return;` count as ordinary source since the evening of the 25th, under `chosen form`. Whether others stand without a flag is for the reading above to find | `homm4 debt --sites flagged`, [levers.md](levers.md) |
| No constant, type or declaration that nobody uses | Of 6 such constants of the original 5 say that they are dead, one does not yet. 2 typedefs and 5 forward declarations have not been judged | |
| One order of the includes | 326 files have the standard headers first, 356 those of the game. Heroes III is no better | [code-form.md](code-form.md) |
| What the order of the executable says | known and used; it gets a page of its own when the link is finished | `homm4 order`, [matching](../matching/README.md) |
| A page for each tool | each of the 32 commands is explained somewhere, most of them on one page | [data-flow.md](../tooling/data-flow.md) |

Nobody changes the order of includes for its look alone. It can move code, and an exact function is worth more.

## Done

### Names and types

| Task | How it stands | Present number |
| --- | --- | --- |
| Names of ours say what the code does, not more | read for this alone: all but 20 files, and some 190 names changed. An exact function under a wrong name is still wrong | [name-review.md](name-review.md) |
| No names without a meaning, `ELEMENTS_OF` for the length of an array | nothing open | `homm4 debt` |
| Members are named by what reads them | 144 names without a meaning are kept with a reason, because nothing reads them | [members.md](members.md) |
| Access, `virtual`, `const`, `class` or `struct`, and types as the decorated names have them | no other spelling; what Complete does otherwise has 247 rows with the reason | `homm4 debug-map` |
| `bool` by the decorated name, `true` and `false` for it | nothing open | [boolean-types.md](boolean-types.md) |
| No number where the type is an enum | nothing open | [enums-constants.md](enums-constants.md) |
| A bare number gets the name of its quantity | nothing open; 2,477 are right as numbers, by a rule or with a reason | [enums-constants.md](enums-constants.md) |
| Two enums with equal words are one, or there is a reason for two | the debug build names both of a pair, but for three with a reason | `homm4 debt --kept "same enum twice"` |

### Code

| Task | How it stands | Present number |
| --- | --- | --- |
| A class, constant, table or function body stands in one place | nothing open; 44 stand twice, each with its reason | `homm4 debt` |
| What another file defines is declared in its header only | nothing open, 12 with a reason | `homm4 debt --kept "declared in a source"` |
| No C casts, and a reason for each unusual one | nothing open | [casts.md](casts.md) |
| `goto`, comma, assignment in a condition: only with a reason | nothing open | [control-flow.md](control-flow.md) |
| `a = b = 0` only where the original has it | 9 places; the debug build proves 7 of them, the other two are in functions that it does not have | |
| Nothing written out that the compiler writes itself | nothing open | `homm4 debt` |
| No inline pragmas, `__forceinline`, `volatile` or `register` | none | |
| An argument that nearly every call repeats is a default | 43 parameters of 36 functions; 3,280 calls became shorter | [default-arguments.md](default-arguments.md) |
| Long conditions, deep nesting and limits are read once | 116 places. None changed its form, because the debug build or the code speaks for it | |
| Each warning of clang has a verdict | each place was read, and none was a mistake of ours. The game has some, each with a remark | `homm4 debt --kept "warning of clang"`, [compiler-warnings.md](compiler-warnings.md) |
| A local that nobody reads says so | `Dead in retail (never read)`, or a word on what the statement is for | [compiler-warnings.md](compiler-warnings.md) |
| `new[]` goes with `delete[]` | one place does not, in `t_font`; it is an error of the game. Checked by the names of the pointers | |
| Headers compile alone and include what they use | 46 includes cut. What seems unused and stays is proven or needed | |
| `__LINE__` has the number of the original | 25 places, by `#line` | [code-form.md](code-form.md) |

### Comments and form

| Task | How it stands | Present number |
| --- | --- | --- |
| Comment, claim, definition, in this order; 100 columns; evidence in its own paragraph | nothing open | `homm4 claim-comments` |
| One spelling for errors and dead code of the original | 182 `Retail bug:`, 865 `Dead in retail (why):` | |
| One word for one thing | the debug build and the debug map, not ten names for them | [naming.md](../matching/naming.md) |
| No code in comments | none, but for older code of the game that explains a dead local | `homm4 debt` |
| Each file says what it holds | every header; a source only if no header says it, 81 of 643 | [code-form.md](code-form.md) |
| Names in columns, small letters in hexadecimal, `DATA` above the variable | done in all files, 1,695 lines for the columns | [code-form.md](code-form.md) |

### What is known of the original

| Task | How it stands | Present number |
| --- | --- | --- |
| Each function of the debug build that we lack has a verdict | 412 rows, the log of the network among them | `config/inlines/lost.tsv`, `config/reviews/absent.tsv` |
| Each function of ours without an address has a witness or a reason | 381 of 12,924 have neither an address nor a name in the debug build, and are not marked as dead. Each has its reason: 308 in the database, 69 in the reading ledger, 4 in a comment. Most are new in Complete. Nobody calls some of ours | `config/inlines/game.tsv`, `config/inlines/read` |
| No row in a table that covers nothing any more | nothing open | `homm4 debt --stale` |
| Libraries are whole, with their own headers, and changes are patches | all of zlib 1.1.3; the headers of Bink and Miles; DirectX 8.0 from its SDK | [vendor](../../vendor/README.md) |
| Which library stands where, with the proof | all objects of the link | [linked-objects.md](../reference/linked-objects.md) |

### Pages and projects

| Task | How it stands | Present number |
| --- | --- | --- |
| A page for each kind of cleanup | 12 pages | [README.md](README.md) |
| A project for Visual C++ 6 | `src/heroes4.dsw`. Its flags agree with ours; it has not been opened in the IDE yet | `homm4 projects` |
| For players: errors and cut features | read in the code; 17 of the errors measured in maps, tables and saved games, three seen in the running game | [bugs.md](../research/bugs.md), [dead-code.md](../research/dead-code.md) |
| What comes from Heroes II | 22 functions, 8 KB of common code | [ancestry.md](../research/ancestry.md) |
| Fixed limits | sizes of lists, and what a saved game cuts | [engine-limits.md](../engine-limits.md) |
| Readers of the file formats that do not depend on the game's code | five, in Rust | [formats](../formats/README.md) |
| No private paths or texts, no single-use scripts in the repository | none | |

## Does not apply

- **`NULL` for null pointers.** The asserts of the debug build compare with 0, and none has `NULL`:
  [null-constants.md](null-constants.md).
- **`g_` and `s_` in front of variables.** The debug map proves 116 of the 122 names without a prefix.
- **Line numbers of another build.** The debug map has none, and the Mac program has no symbols.
- **The commands for several branches** (`ripple`, `land`, `clean`). There is one branch.
- **Pages on the editors and on MFC.** We reconstruct the game alone, and it does not use MFC.

## What the comparison found in the game

Three checks that Heroes III does not have came out of this, and each found errors of the game: divisions of whole numbers
whose fraction is lost, comparisons with NaN, and calls that reach another function than their name says. The computer
does not wear shields, does not exchange an artifact for a better one, and has no random part in what it does in combat, all
because of one of the three. [compiler-warnings.md](compiler-warnings.md) has the places.

One error of the debug build is gone in Complete: the action of a script that raises the defense of a hero raised the
attack.
