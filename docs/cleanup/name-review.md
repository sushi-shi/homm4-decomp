# Names that are ours

Two tables list every name of the source that no witness of the original has: functions, classes, enumerations and their values,
constants, variables and members. The game's is [config/reviews/name-review.tsv](../../config/reviews/name-review.tsv), that of the
campaign editor's own files [config/reviews/editor/name-review.tsv](../../config/reviews/editor/name-review.tsv). A name that is in
neither, and is not a parameter or a local, is the original one, and nobody changes it. The rules for choosing a name are in
[naming](../matching/naming.md).

The game:

<!-- names:start -->
| Kind | All | Proven | Ours, with a hint | Ours, without | Of ours, judged |
| --- | ---: | ---: | ---: | ---: | ---: |
| functions | 10,365 | 9,373 | 645 | 347 | 992 |
| classes | 1,713 | 1,650 | 2 | 61 | 63 |
| enumerations | 158 | 116 | 3 | 39 | 42 |
| values of enumerations | 2,629 | 6 | 1,534 | 1,089 | 2,623 |
| constants and tables | 2,766 | 277 | 1,052 | 1,437 | 2,489 |
| global variables | 326 | 191 | 2 | 133 | 135 |
| members | 5,041 | 33 | 837 | 4,171 | 5,008 |
<!-- names:end -->

The campaign editor. "Proven" means its own type information, the game's map for what it derives from, or a class of MFC:

<!-- names of the editor:start -->
| Kind | All | Proven | Ours, with a hint | Ours, without | Of ours, judged |
| --- | ---: | ---: | ---: | ---: | ---: |
| functions | 4,334 | 693 | 311 | 3,330 | 3,641 |
| classes | 848 | 683 | 12 | 153 | 165 |
| enumerations | 18 | 0 | 0 | 18 | 18 |
| values of enumerations | 138 | 0 | 4 | 134 | 138 |
| constants and tables | 753 | 0 | 466 | 287 | 753 |
| global variables | 42 | 0 | 1 | 41 | 42 |
| members | 1,972 | 0 | 2 | 1,970 | 1,972 |
<!-- names of the editor:end -->

## What the table says

`homm4 name-review --write` makes it from the source, from `config/symbols` and from the type information in both programs. A row has the kind,
the name with its class (`-` for an unnamed namespace), the file, and the best hint there is:

| Hint | Meaning |
| --- | --- |
| `map` | the debug map has a function of this class and name, but that it is the one at this address is a proposal |
| `proposed B`, `proposed C` | homm4-symbols gives this function to the address, and the debug map has no such name. The letter is its tier. What a B rests on stands in that project and not here: look there before you change such a name |
| `as X` | a witness has the last part of the name, but in another class. It proves nothing here |
| `as in UNIT` | the debug map has a constant or variable of this name in another unit, as with the many `k_version` |
| `get_x`, `is_x`, `has_x`, `x`, `set_x` | the class has this function in the debug map, so the member behind it was most likely called `m_x` |
| `text: X` | the last part of the value is a text of the source, most often the keyword of a table |
| `key: X` | the constant is a text, and its name says what its key says |
| `-` | none: the name says what we think the thing is |

The last two columns are written by hand, and `--write` keeps them:

| Verdict | What `why` says |
| --- | --- |
| `keep` | the writer or the reader that shows that the name is right |
| `native` | the witness that has the name and that the command does not know |
| `rename NEW` | what the thing does. The row goes when the source has the new name |
| `unresolved` | what would settle it |

An empty verdict means that nobody has judged the name. If a judged name disappears in another way, the command says so and repeats
what the verdict was. A name has to be judged again when a reader finds that its thing does something else; the command cannot know that.

## What counts as proof

- A function: the debug map has its class and name, and the pairing with the address is certain (tier A or B). A function
  without an address, one that is always expanded, needs only the name. The name in a base class is enough, because an
  override has the name of what it replaces. So is that of a class of Windows, MFC or the C++ library.
- A class or an enumeration: the name stands, with the classes around it, in a decorated name of the debug map or in the type
  information of `heroes4.exe` or `campaign_editor.exe`. In which file an unnamed namespace stood does not count, because classes
  moved between 2002 and Complete.
- A constant or a variable: the debug map has it, for one of a source file in the same unit. It has only those that take a place in
  memory, so most constants can never be proven.
- A value or a member: an assert of the debug build quotes it, and no other class that this source sees has one of this name.
  The map cuts these texts after 32 characters.

`homm4 name-review NAME` prints what proves a name, and `--proven KIND` lists all of a kind.

Constructors, destructors and operators have no names of their own, and what a macro such as `DECLARE_DYNAMIC` declares is no name of
the source. Parameters and locals are not in the table: all of them are ours, except the few that an assert quotes. The toolkit of the
editor is a bought library, whose names the vendor published: [toolkit-names.tsv](../../config/reviews/editor/toolkit-names.tsv).

## How to work on it

```sh
homm4 name-review                        # the sums
homm4 --image editor name-review         # those of the editor
homm4 name-review m_wounds               # what is known about one name
grep -P "^function\t.*\tmap\t" config/reviews/name-review.tsv
homm4 name-review --write                # after names changed: the rows anew, with the verdicts that they had
homm4 sema shape ADDRESS                 # the function of the debug build: its length, and where it calls what
```

1. **`map`**: compare the function in our debug build with the one in the map. The same length and the same calls at the same
   places prove the pairing.
2. **`-`**: look at all who read and write the thing, and ask whether the name says what they do with it. That a function is
   exact proves nothing about a name. In Heroes II an exact function had `computerMonstersFlee`, a name of ours that was taken
   over from its sister function for human players, above the branch that gives the computer's hero its experience and its
   skeletons, and readers concluded that the computer gets neither.
