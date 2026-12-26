# Names that are ours

[config/reviews/name-review.tsv](../../config/reviews/name-review.tsv) lists every name of the source that no witness of the
original has: functions, classes, enumerations and their values, constants, variables and members. A name that is not in the
table and not a parameter or a local is the original one. The rules for choosing a name are in
[naming](../matching/naming.md).

<!-- names:start -->
| Kind | All | Proven | Ours, with a hint | Ours, without |
| --- | ---: | ---: | ---: | ---: |
| functions | 10,065 | 9,099 | 45 | 921 |
| classes | 1,711 | 1,556 | 0 | 155 |
| enumerations | 153 | 100 | 0 | 53 |
| values of enumerations | 2,557 | 6 | 1,523 | 1,028 |
| constants and tables | 2,396 | 301 | 0 | 2,095 |
| global variables | 327 | 190 | 0 | 137 |
| members | 5,040 | 33 | 804 | 4,203 |
<!-- names:end -->

## What the table says

`homm4 name-review` makes it from the source and from `config/symbols`, so nobody edits it. A row has the kind, the name with
its class (`-` for an unnamed namespace), the file, and the best hint there is:

| Hint | Meaning |
| --- | --- |
| `map` | the debug map has a function of this class and name, but that it is the one at this address is a proposal |
| `get_x`, `is_x`, `has_x`, `x`, `set_x` | the class has this function in the debug map, so the member behind it was most likely called `m_x` |
| `text: X` | the last part of the value is a text of the source, most often the keyword of a table |
| `-` | none: the name says what we think the thing is |

## What counts as proof

- A function: the debug map has its class and name, and the pairing with the address is certain (tier A or B). A function
  without an address, one that is always expanded, needs only the name. The name in a base class is enough, because an
  override has the name of what it replaces.
- A class or an enumeration: the name stands in a decorated name of the debug map or in the type information of Complete.
- A constant or a variable: the debug map has it. It has only those that take a place in memory, so most constants can never
  be proven.
- A value or a member: an assert of the debug build quotes it, and no other class that this source sees has one of this name.
  The map cuts these texts after 32 characters.

Constructors, destructors and operators have no names of their own. Parameters and locals are not in the table: all of them
are ours, except the few that an assert quotes.

## How to work on it

```sh
homm4 name-review                        # the sums
homm4 name-review m_wounds               # what is known about one name
grep -P "^function\t.*\tmap$" config/reviews/name-review.tsv
homm4 sema shape ADDRESS                 # the function of the debug build: its length, and where it calls what
```

1. **`map`**: compare the function in our debug build with the one in the map. The same length and the same calls at the same
   places prove the pairing.
2. **`-`**: look at all who read and write the thing, and ask whether the name says what they do with it. That a function is
   exact proves nothing about a name. In Heroes II an exact function had `computerMonstersFlee`, a name of ours that was taken
   over from its sister function for human players, above the branch that gives the computer's hero its experience and its
   skeletons, and readers concluded that the computer gets neither.
