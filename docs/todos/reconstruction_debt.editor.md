<!-- Written by `homm4 --image editor debt --write-readme`; do not edit. -->
# Editor reconstruction debt

Use `homm4 --image editor debt --sites KIND` to review the editor's own files. The [editor review](../cleanup/editor.md)
tracks the work. Exceptions belong in `config/reviews/editor/debt.tsv`. The two game debug checks do not apply.

|  | Kind | Open | Kept by a row | By a comment | What it is |
| --- | --- | ---: | ---: | ---: | --- |
| [ ] | flagged | 7 | 0 | 0 | a lever that makes its function exact, or a body of ours for a lost one; each has a row in docs/cleanup/levers.editor.md |
| [ ] | chosen form | 41 | 0 | 0 | a comment that says that one of several ordinary forms is chosen and not proven, for the match or among equals |
| [x] | 0 or 1 as bool | 0 | 0 | 0 | a number where a bool is wanted |
| [x] | true or false as number | 0 | 0 | 0 | a bool where a number is wanted |
| [x] | number for an enum | 0 | 0 | 0 | a case or a comparison with a bare number although the other side is an enum |
| [x] | enum kept as int | 0 | 25 | 0 | a member, parameter, result or variable of a whole type that meets the values of one enum and of no other |
| [x] | bare number | 0 | 91 | 0 | 3 or more, outside of constants, tables and enums |
| [x] | needless cast | 0 | 9 | 0 | to the type that the value has already, or a step of an enum without enum_add or enum_incr |
| [x] | reinterpret_cast | 0 | 7 | 0 | that no function or field of Windows or of a library asks for; from void* a static_cast does it |
| [x] | const_cast | 0 | 3 | 0 | takes `const` off |
| [x] | C cast | 0 | 0 | 0 | (type)x |
| [x] | placeholder | 0 | 42 | 0 | a declaration whose name says that its meaning is not known |
| [x] | same class twice | 0 | 4 | 0 | a class of this name with a body in several files |
| [x] | same enum twice | 0 | 8 | 0 | two enumerators of these names in another enum too |
| [x] | same constant twice | 0 | 0 | 0 | a constant of this name and value in several files; each file has its own versions |
| [x] | same table twice | 0 | 0 | 0 | an initializer of four or more elements that stands somewhere else too |
| [x] | same function twice | 0 | 82 | 0 | a body of twelve or more tokens that stands somewhere else too |
| [x] | declared in a source | 0 | 0 | 0 | a function or variable of another file, declared outside of its header |
| [x] | goto | 0 | 1 | 0 | a jump to a label |
| [x] | bare block | 0 | 47 | 2 | braces that belong to no statement |
| [x] | device for the inliner | 0 | 20 | 4 | a form that costs units of its budget and that nobody writes for its own sake |
| [x] | argument like the default | 0 | 0 | 0 | a call that writes out what the parameter has as its default; `homm4 defaults --fix` leaves it out |
| [x] | assignment in a condition | 0 | 5 | 0 | `if (x = f())` |
| [x] | comma operator | 0 | 0 | 0 | outside of the head of a for |
| [x] | condition as statement | 0 | 0 | 0 | c ? f() : g(); |
| [x] | compiler expansion | 0 | 10 | 0 | written out although the compiler writes it |
| [x] | evidence | 0 | 0 | 0 | an Evidence paragraph longer than six lines |
| [x] | address in a comment | 0 | 0 | 0 | outside of an Evidence paragraph |
| [x] | score in a comment | 0 | 0 | 0 | a percentage, or what makes a function exact |
| [x] | warning of clang | 0 | 16 | 0 | a value that may be missing, a name that hides another, a case that falls through, and more of this sort |
| [x] | said to be unused | 0 | 0 | 0 | a comment that calls something unused, without the heading Dead in retail |
| [x] | dead code | 0 | 0 | 0 | a function without a claim and without that heading whose name stands nowhere else, or a heading in other words |
