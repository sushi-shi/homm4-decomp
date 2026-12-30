# Enumerations and constants

A value that names a kind, such as a town, a skill or an answer of a dialog, has an enumeration, and variables, parameters
and members have that type. A number that means something has a name. Two values that happen to agree keep two names.

## What proves them

- The decorated names of the debug map have the enumeration in them, `W4` and its name: `?get_keyword@@YA?AV...@W4t_town_type@@@Z`.
- `config/symbols/variables.tsv` has the constants that take a place in memory, with their names, and the texts of the
  asserts, which quote the source: `m_gender != k_gender_unknown`.
- The keywords of the tables name the values of many enumerations, in their order.

Enumerations are called `t_...` and their values `k_...`, as in the debug map. A name of ours says so in the comment above:
[naming](../matching/naming.md).

## One row for each enumeration

[config/reviews/enums.tsv](../../config/reviews/enums.tsv) has every enumeration of the game, and
[the editor's table](../../config/reviews/editor/enums.tsv) those of its own files: the file, the type with the classes around it, the values,
what proves the name of the type, and leads. A block without a name is called after its first value, `t_font::{k_width}`. The leads
come from comparing words: a type that nothing uses, values that nobody uses or that are only numbered, a block
with half of its words in another one. They ask a question and prove nothing. That two blocks have equal numbers proves nothing either;
they are one only if the same code makes and reads both.

`homm4 enums --write` writes the tables and keeps the last two columns, which are written by hand:

| Verdict | Meaning, and what `why` says |
| --- | --- |
| `canonical` | the block for its quantity, which others use: who makes the value and who reads it |
| `retain` | it stays as it is although a lead speaks against it: why the two are different quantities, or what proves the unused value |
| `reuse ENUM` | its values belong to that enumeration. The row goes with the block |
| `constant` | no kind of thing but a number with a name, which may stay in an enumeration as the authors did it |
| `unresolved` | what would settle it |

If the values change after the verdict, it becomes `check` and tells what it was. Every block starts without a verdict.
`homm4 enums NAME` prints one of them, `--open` those without a verdict. The table and the rule are those of Heroes III (`homm3 enums`).

## Steps and sums

Visual C++ 6 does not add a number to an enumeration without a cast. The authors had three helpers for it, which the debug map
names; they stand in [enum_operators.h](../../include/game/enum_operators.h):

| Instead of | Write |
| --- | --- |
| `for (...; color = t_player_color(color + 1))` | `for (...; enum_incr(color))` |
| `level = t_skill_mastery(level - 1)` | `enum_decr(level)` |
| `t_town_building(k_building_library_1 + i)` | `enum_add(k_building_library_1, i)` |

The debug build also shows where they are not: `homm4 sema shape` lists the calls of a function there, and `enum_add` is one of
them. Where it is missing, the authors wrote a cast, and it stays.

## An int that is a kind

A variable, member, parameter or result that takes the values of one enumeration has its type, unless something proves the
number. These are the witnesses, of which each has decided some places:

| Where | What tells |
| --- | --- |
| parameter, result | the decorated name: `H` is an `int`, `W4t_x` the enumeration. A member that such a parameter fills without a cast is an `int`, too |
| bits of a class | Visual C++ 6 reads the bits of an enumeration with their sign. `direction : 5` of a path is one, the terrain and the road of a tile are not |
| short or byte in a class | the size of the class: `config/retail/class-sizes.tsv` |
| value that goes into a file | `put` and `get` make a copy for each type, and the debug map has all of them: no `put<t_object_kind>`, so that member is an `int` |
| step of a loop | `enum_incr` is a call in the debug build. Where `homm4 sema shape` says "equal", an `i++` in our source is the original's |
| byte from a file | the size that is read; the cast stands there, and the variable behind it has the type |
| result of a dialog | `run_modal` gives an `int` |

If nothing tells, the code decides: where a function falls with the type, the number stays, with the reason beside it. First see
whether it falls for the type or for the header that brings it: the second is no reason, since
[the number of names in front](../reference/names-in-front.md) can be told to the compiler.

A subtype of an object on the map is an `int`, for each kind of object numbers its own. Its values have the names of the
keywords in `adv_object_type.cpp`, once for each kind of object.

## Numbers

A number needs no name if the code beside it says what it is: a percentage of 100, a mask, a place on the screen, the length of a
text in quotes, the size of a font in `get_font`, a color. Everything else gets
a constant at the top of the file, or in the header of its owner if two units use the same thing. Before you join two
constants, look at what makes and what reads each value; the prices of three buildings are not one constant because all are
1,000.

**A version of a file** has the name of what came with it, not of its number: `k_saved_game_version_with_password`.
[map_version.h](../../include/game/map_version.h) has those of a campaign, a map, its cells and its objects, for the game and the
campaign editor alike, and [saved_game_version.h](../../include/game/saved_game_version.h) those of a saved game. What one class
reads for itself stands in its source, and its newest version is `k_version` there, as in the debug map. The conditions of the
asserts keep their numbers, since the debug map has `version >= 4` in one of them and the debug build the length of the others.

**A constant in a header can change a function that does not use it.** Each name in front of a function counts, and a few functions
turn with that number: `choose_next_month_creature` (0x4d8ef0), `dig` (0x4ac160), `create_garrison_window` (0x6b7410), `dirty`
(0x77ed10) and `t_new_map_item::set` (0x7b1c60) in the game, `import_text` (0x54be90) and two functions called `read` (0x54fdd0, 0x5e4ac0)
in the editor. An enumeration is no way around it: its type counts, and so does each value. **That is no reason to leave a number
without its name.** The name goes into the header where it belongs, and `homm4 names-in-front --write` finds what the compiler has to be
told so that the function is the original's again: [the number of names in front](../reference/names-in-front.md). Only the sum counts, and
in rounds of 64, so two changes that each turn a function can be right together.

The unit may also read something that it should not:
[three examples](../vc6/counters.md#a-function-that-falls-when-its-unit-reads-a-header-more).

A dialog gives an `int` back, and each dialog has its own enumeration for it, so `m_modal_result` stays an `int`. The number
beside a keyword in a table stays one too.

## Names and numbers by value

`homm4 enums` also puts all enumerators, constants, macros and bare numbers with the same value side by side, by the place that takes
them: a member, a parameter, a result, a variable, an index. So it finds a number that some files name and others write bare, and two
names for one quantity. The method is that of Heroes III, `homm3 enums --by-value`.

```sh
homm4 enums --by-value --summary        # how many names and numbers there are, and what the numbers are
homm4 enums --value 5                   # every name, every number and every place of the 5; may be given again
homm4 enums --duplicates                # the values that have names in two domains
homm4 enums --cross-file --summary      # the places that get one value in two files or more
homm4 enums --mixed                     # of these the ones where a bare number stands and a name is there for it
homm4 enums --mixed --min-files 1       # also those of a single file; --min-files 5: only in so many
homm4 --image editor enums --mixed      # the editor's own files, beside those of the game that it compiles
```

Each enumeration is a domain, and so are the constants of one scope of a file. A getter counts as its member, a parameter as the member
that takes it, a virtual function as the one that it overrides, and a local as the thing that it is a copy of. The first run asks clang
about every unit, a minute for the game and five for the editor; after that only about those that changed. Every run writes
`names.tsv`, `places.tsv` and `numbers.tsv` into `build/gen/enums/`; the last one has each bare number of the source with its class:

| Class | What it is |
| --- | --- |
| a name brings the same value there | read these first |
| a domain of the place has the value | the place has the type of an enumeration, or takes its variables or other values of it by name: `armies[side]` here and `armies[0]` there |
| tested, and nobody has a name for it | somebody asks with `==` or a `case` which value it is |
| tested only with 0 or -1 | whether there is something at all |
| version | of a file or a part of it |
| number, amount, geometry, length, index, table, bits | the place counts, measures or lists something. A name that brings the same value there has a class of its own |
| transport | a place that takes values of more than six domains, or of any, as a template does |
| sign test, loop start, arithmetic, definition and the like | no kind of thing |

**The small values count like the others.** A 0, 1, 2 or 3 is a kind as often as a 7, so nothing is left out for being small, and the
table of `--summary` has a column for each of them. `homm4 debt` shows bare numbers from 3 on only.

### The verdict on each place

[config/reviews/value-places.tsv](../../config/reviews/value-places.tsv) has a row for every place with one of its values, and
[the editor's table](../../config/reviews/editor/value-places.tsv) those with a place in its own files: the place, the value, the names
that bring it there, how many bare numbers do, the verdict and why. A row has no line of a file, so that it stays when the source is
edited. Where two functions have the same name, the file stands behind the place, and `#2` for the second one there.

| Verdict | The bare numbers of the place |
| --- | --- |
| `named` | there are none; names of several domains meet here, and that is right |
| `partly` | some have their name now, and `why` says what keeps the others |
| `no name` | they are a kind of thing for which there is no name. `why` says what the value means, from the code |
| `library` | a value of Windows, DirectX, Miles, Bink or the libraries of VC6, whose headers have no name for it |
| `type` | the place is an `int` and should be an enumeration |
| `original` | a name fits, but with it a function is not the original's |
| `version` | a version of a file or of a part of it, and what came with it has no name |
| `number`, `amount`, `geometry`, `length`, `index`, `arithmetic` | they are no kind of thing |
| `transport` | the place carries anything |
| `coincidence` | the name that has this value there means something else |

`homm4 enums --write` writes both this table and that of the enumerations, and keeps `verdict` and `why`, which are written by hand. If
another name or one more bare number comes to a place after its verdict, it becomes `check` and tells what changed. A place whose numbers
all got the name of one domain leaves the table. `homm4 enums --open` prints what has no verdict, and the other commands show it first:

```sh
homm4 enums --place m_modal_result      # the places with this text in their name, with each line of the source
homm4 enums --cross-file --open         # of the places in two files or more those without a verdict
homm4 enums --by-value --summary        # also how many places have which verdict
```

On 30 December 2026 all 7,467 places of both programs were read, and 530 numbers got their names. So a number that stays bare has been asked
for its meaning. `no name` is the list to begin with when somebody looks for a kind of thing that the authors must have had a word
for: `grep -P '\tno name\t' config/reviews/value-places.tsv`.

Equal numbers prove nothing here either. Two dialogs may both give a 1 back and mean different things. Look at who makes the value and who
reads it. Read a name in an assert as proven only where the debug map has the text.

## How to search

```sh
homm4 debt --sites "number for an enum"
homm4 debt --sites "enum kept as int"
homm4 debt --sites "needless cast:step of an enum"
homm4 debt --sites "bare number" | less
homm4 debt --sites "same constant twice"
```

"Enum kept as int" is a question about a declaration: a member, a bit field, a parameter, a result or a variable of a whole type that
meets the values of one enumeration, in any unit, and of no other. Meeting is a comparison, an assignment, an argument, a `return`, a
`case`, or a cast of it to that type; a comment that names the type counts, too. What a decorated name proves to be an `int`
is not shown. A type that is right as `int` gets a row, for example because the number is an index or a dialog's control wants an
`int&`. With the right type at the declaration most casts and bare numbers show up by themselves, so begin there.

On 25 December 2026: no number in place of an enumeration (1 stays, a mistake of the game itself), 651 bare numbers in 158 files
(1,879 stay). 22 constants stand in several files: a header of their own would change
what the compiler has seen before the code, and nothing says that there was one.
[Reconstruction debt](../todos/reconstruction_debt.md) has the numbers of the last round.
