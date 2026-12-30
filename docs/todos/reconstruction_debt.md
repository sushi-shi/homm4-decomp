<!-- Written by `homm4 debt --write-readme`; do not edit. -->
# Reconstruction debt

What a reconstruction leaves in the source and its authors would probably not have written, over `src/game` and
`include/game`. A count is a list to read, not a number of errors: a cast can be right, and a constant can stand in two
files because the original had it so. `homm4 debt --sites KIND` lists the places. What was read and stays has a row with
the reason in [config/reviews/debt.tsv](../../config/reviews/debt.tsv) and counts as kept. A comment keeps a place where it
says `Dead in retail` of a local, or above the function that one of its forms is chosen or flagged: `homm4 debt --kept KIND`
shows these too. The [source cleanup](../cleanup/README.md) says how a place is closed.

|  | Kind | Open | Kept by a row | By a comment | What it is |
| --- | --- | ---: | ---: | ---: | --- |
| [ ] | flagged | 11 | 0 | 0 | a lever that makes its function exact, or a body of ours for a lost one; each has a row in docs/cleanup/levers.md |
| [ ] | chosen form | 139 | 0 | 0 | a comment that says that one of several ordinary forms is chosen and not proven, for the match or among equals |
| [x] | proven name | 0 | 6 | 0 | a variable, class or assert of the debug build that no source has under this name |
| [x] | call 2002 lacks | 0 | 0 | 0 | an inline function that the debug build has first in a later object, or nowhere, and a sister of it here |
| [x] | 0 or 1 as bool | 0 | 0 | 0 | a number where a bool is wanted |
| [x] | true or false as number | 0 | 92 | 0 | a bool where a number is wanted |
| [x] | number for an enum | 0 | 0 | 0 | a case or a comparison with a bare number although the other side is an enum |
| [ ] | enum kept as int | 28 | 82 | 0 | a member, parameter, result or variable of a whole type that meets the values of one enum and of no other |
| [ ] | bare number | 3 | 1,744 | 0 | 3 or more, outside of constants, tables and enums |
| [x] | needless cast | 0 | 16 | 0 | to the type that the value has already, or a step of an enum without enum_add or enum_incr |
| [x] | reinterpret_cast | 0 | 21 | 0 | that no function or field of Windows or of a library asks for; from void* a static_cast does it |
| [x] | const_cast | 0 | 41 | 0 | takes `const` off |
| [x] | C cast | 0 | 8 | 0 | (type)x |
| [x] | placeholder | 0 | 144 | 0 | a declaration whose name says that its meaning is not known |
| [x] | same class twice | 0 | 3 | 0 | a class of this name with a body in several files |
| [ ] | same enum twice | 72 | 21 | 0 | two enumerators of these names in another enum too |
| [x] | same constant twice | 0 | 10 | 0 | a constant of this name and value in several files; each file has its own versions |
| [x] | same table twice | 0 | 5 | 0 | an initializer of four or more elements that stands somewhere else too |
| [x] | same function twice | 0 | 16 | 0 | a body of twelve or more tokens that stands somewhere else too |
| [x] | declared in a source | 0 | 19 | 0 | a function or variable of another file, declared outside of its header |
| [x] | goto | 0 | 4 | 0 | a jump to a label |
| [x] | bare block | 0 | 24 | 0 | braces that belong to no statement |
| [x] | device for the inliner | 0 | 83 | 217 | a form that costs units of its budget and that nobody writes for its own sake |
| [x] | argument like the default | 0 | 0 | 0 | a call that writes out what the parameter has as its default; `homm4 defaults --fix` leaves it out |
| [x] | assignment in a condition | 0 | 6 | 0 | `if (x = f())` |
| [x] | comma operator | 0 | 4 | 0 | outside of the head of a for |
| [x] | condition as statement | 0 | 0 | 0 | c ? f() : g(); |
| [x] | compiler expansion | 0 | 9 | 0 | written out although the compiler writes it |
| [x] | evidence | 0 | 0 | 0 | an Evidence paragraph longer than six lines |
| [ ] | address in a comment | 1 | 2 | 0 | outside of an Evidence paragraph |
| [ ] | score in a comment | 1 | 5 | 0 | a percentage, or what makes a function exact |
| [ ] | warning of clang | 3 | 137 | 0 | a value that may be missing, a name that hides another, a case that falls through, and more of this sort |
| [ ] | said to be unused | 3 | 18 | 0 | a comment that calls something unused, without the heading Dead in retail |
| [x] | dead code | 0 | 0 | 0 | a function without a claim and without that heading whose name stands nowhere else, or a heading in other words |
