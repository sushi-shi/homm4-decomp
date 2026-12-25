<!-- Written by `homm4 debt --write-readme`; do not edit. -->
# Reconstruction debt

What a reconstruction leaves in the source and its authors would probably not have written, over `src/game` and
`include/game`. A count is a list to read, not a number of errors: a cast can be right, and a constant can stand in two
files because the original had it so. `homm4 debt --sites KIND` lists the places. What was read and stays has a row with
the reason in [config/reviews/debt.tsv](../../config/reviews/debt.tsv) and counts as kept. The
[source cleanup](../cleanup/README.md) says how a place is closed.

|  | Kind | Open | Kept | What it is |
| --- | --- | ---: | ---: | --- |
| [ ] | proven name | 22 | 3 | a variable, class or assert of the debug build that no source has under this name |
| [x] | 0 or 1 as bool | 0 | 0 | a number where a bool is wanted |
| [ ] | true or false as number | 23 | 67 | a bool where a number is wanted |
| [x] | number for an enum | 0 | 1 | a case or a comparison with a bare number although the other side is an enum |
| [ ] | enum kept as int | 2 | 22 | an int that receives a value of an enum, and no other number |
| [ ] | bare number | 654 | 1,883 | 3 or more, outside of constants, tables and enums |
| [ ] | needless cast | 3 | 12 | to the type that the value has already, or a step of an enum without enum_add or enum_incr |
| [ ] | reinterpret_cast | 3 | 18 | that no function or field of Windows or of a library asks for; from void* a static_cast does it |
| [x] | const_cast | 0 | 41 | takes `const` off |
| [ ] | C cast | 2 | 8 | (type)x |
| [ ] | placeholder | 4 | 145 | a declaration whose name says that its meaning is not known |
| [x] | same class twice | 0 | 3 | a class of this name with a body in several files |
| [x] | same enum twice | 0 | 12 | two enumerators of these names in another enum too |
| [ ] | same constant twice | 7 | 15 | a constant of this name and value in several files; each file has its own versions |
| [x] | same table twice | 0 | 5 | an initializer of four or more elements that stands somewhere else too |
| [ ] | same function twice | 3 | 9 | a body of twelve or more tokens that stands somewhere else too |
| [x] | declared in a source | 0 | 11 | a function or variable of another file, declared outside of its header |
| [ ] | goto | 4 | 0 | a jump to a label |
| [ ] | bare block | 2 | 22 | braces that belong to no statement |
| [ ] | device for the inliner | 14 | 62 | a form that costs units of its budget and that nobody writes for its own sake |
| [ ] | assignment in a condition | 12 | 0 | `if (x = f())` |
| [ ] | comma operator | 5 | 0 | outside of the head of a for |
| [x] | condition as statement | 0 | 0 | c ? f() : g(); |
| [ ] | compiler expansion | 8 | 2 | written out although the compiler writes it |
| [ ] | evidence | 1 | 0 | an Evidence paragraph longer than six lines |
| [ ] | address in a comment | 5 | 0 | outside of an Evidence paragraph |
| [ ] | score in a comment | 21 | 0 | a percentage, or what makes a function exact |
| [ ] | said to be unused | 9 | 11 | a comment that calls something unused, without the heading Dead in retail |
| [ ] | dead code | 1 | 0 | a function without a claim and without that heading whose name stands nowhere else, or a heading in other words |
