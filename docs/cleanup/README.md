# Source cleanup

A function that is exact can still be written as nobody at New World Computing would have written it. The cleanup removes
what a reconstruction leaves behind, without giving up what is proven. It follows
[homm3-decomp](https://github.com/sushi-shi/homm3-decomp/blob/decomp-complete-4.0/docs/cleanup/README.md). As there,
a lever is accepted only for a function that it makes exact, and it is flagged: [levers.md](levers.md).

The [game audit](audit.md) lists the tasks and the commands that count what remains. Its [whole-file review](code-review.md)
covered the game files present at the time. The [campaign editor review](editor.md) has its own queue and evidence.

A second round goes through both programs with one rule: **what comes from a real source stays, and everything else is questioned**,
names, enumerations, constants and helpers alike. Real sources are the names and assert texts of the debug build, the type
information of both programs, decorated names, strings and names of resources, the symbols of the Mac program, the Chinese edition,
the headers of the libraries and their published documentation. [The passes of the second round](audit.md#the-second-round) says
which questions are asked and in which order.

## How to find it

```sh
homm4 debt                          # one line for each kind
homm4 debt town_window              # the same for some units
homm4 debt --sites "goto"           # the places of a kind; KIND:DETAIL narrows it
homm4 debt --write-readme           # the page of all kinds, docs/todos/reconstruction_debt.md
homm4 enums --mixed                 # places that get a value by name in one file and as a bare number in another
```

`homm4 build --fast` prints new places of three kinds at once: devices for the inliner, bare blocks, and comparisons
with `true` or `false`. It also names a [flagged lever](levers.md) without a row and a row without a flag. For what no scan
sees there is the [era-review](../../.agents/skills/era-review/SKILL.md) skill.

## How a place is closed

| Kind | What closes it |
| --- | --- |
| proven name | take the name of the debug build, for the declaration and all uses |
| number for an enum, enum kept as int, bare number | the enumerator or constant whose domain is proven. That two values agree is no reason to share a name |
| same constant, table, enum or class twice | one definition in the header of its owner, if both mean the same thing |
| same function twice | the common base or the helper, unless the type information or the map shows two |
| needless cast, `const_cast`, C cast, `reinterpret_cast` | the real type of the variable or parameter. A cast stays where a library asks for it |
| 0 or 1 as bool, true or false as number | the type that the decorated name proves, then `true` or `false` |
| bare block | the helper whose end it copies. Short lives and shared places in the frame are signs of an inline function |
| device for the inliner | the call, the getter or the statement that really costs so much: [inliner.md](../vc6/inliner.md). Braces round a single statement, a closing `return;` and parentheses may stay, with a word beside them that they are chosen and not proven |
| goto, comma operator, assignment in a condition | plain statements |
| compiler expansion | the constructor, destructor, `new` or conversion that it came from |
| evidence, address or score in a comment | short, and in the paragraph `Evidence:` |
| said to be unused, dead code | the heading `Dead in retail (...)`, or no code |
| argument like the default | `homm4 defaults --fix`: [default arguments](default-arguments.md) |
| warning of clang | a verdict: our mistake, one of the game, or why it is right: [compiler warnings](compiler-warnings.md) |
| placeholder | a proven meaning: [unresolved data fields](../todos/unresolved-data-fields.md) |

A place that was read and stays gets a row in [config/reviews/debt.tsv](../../config/reviews/debt.tsv) with the reason, such as a
witness of the debug build or a rule of a library. "It is exact this way" is no reason alone. A row that covers nothing any more
is reported as spent. Before you delete it, look whether its place is still there under another spelling: when `NULL` replaced `0`,
six rows lost their places in this way and kept their reasons.

Two comments keep a place without a row: `Dead in retail (...)` at a local that nobody reads, and `Chosen for the match, not proven` or
a flag above a function, for what moves the inliner in it. `homm4 debt` counts these in a column of their own, and `--kept` prints
the comment as the reason. The witness of such a local is the debug build, so in a function that the debug build does not have the
heading keeps nothing, and the same goes for a row that cites the debug build for a unit that it lacks. Such a place needs
another witness: a row that names the address in the game.

## What is fitting, and what a person leaves behind

The project's owner has settled two questions that came up again and again:

- **What a person leaves behind is fine.** A forgotten local, braces round one statement, a closing `return;`, a subexpression with a
  name: programmers write these every day. They need a word that they are chosen, and no time is spent on removing them. Not fine
  is what nobody writes for its own sake: a jump to a bare `return`, a bare block that only ends a lifetime, a reference
  or pointer that only holds a register, the body of a helper pasted beside the helper, a helper with one caller that nothing shows, a
  declaration that is there for its number.
- **Dead code under `if (false)` is first a lead.** Such a branch, or an expression whose result is dropped, is what the release build leaves
  of a macro that is empty there: a trace, a log, a timer, an assert. Look for the macro before you call the code a device.

## One page for each kind

- [The form of the code](code-form.md): tabs, braces, the order of a file and the width of comments
- [`bool`, `true` and `false`](boolean-types.md)
- [Enumerations and constants](enums-constants.md)
- [Casts](casts.md)
- [Control flow](control-flow.md): `goto`, bare blocks, loops, assignments in conditions
- [Members](members.md): order, size, and those without a meaning
- [Null pointer constants](null-constants.md)
- [Default arguments](default-arguments.md)
- [Warnings of the compilers](compiler-warnings.md)
- [Names that are ours](name-review.md), what proves the others, and the verdict on each

## Pointers and loop variables

- **A null pointer** is written [`NULL`](null-constants.md) in both the game and the campaign editor.
- **The variable of a loop** stands in the loop, `for (int i = 0; ...)`, or in front of it, `int i;` at the top of the function.
  The authors wrote both, so neither is a mistake to clean up. Three things tell them apart: the first form costs the
  inliner [three tuples more](../vc6/inliner.md#the-same-code-at-another-cost); a variable whose address is taken has
  another place in the frame; and Visual C++ 6 keeps the variable of a loop until the end of the block, so of two loops with
  one name in a block at most one declares it.

## Order of a change

1. Read what the debug build says about the function: `homm4 sema shape` and `homm4 sema inlines`.
2. Change one thing, build the unit, and compare.
3. If a function that was exact falls, find out why before the change goes in. A proven name, type or call stays also
   then; a change of style waits.

Helpers that were lost in the release build are a work of their own: `config/inlines/lost.tsv` has those that the debug map names
and what became of each.
