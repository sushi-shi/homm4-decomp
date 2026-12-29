# Members

A member has a name that says what it holds, `m_` in front, and the type that all its readers and writers agree on. Its place
in the class is proven by the code, its name only by a getter or an assert of the debug build: `get_wounds` makes it
`m_wounds`. In all other cases the name is ours, and the comment above the class says from what it was taken.

## Order and size

- The order in the class is the order of the constructor, and the size stands in front of the `new` that makes the object.
- Many classes have their members mostly in the order of the alphabet. Of those that have the word of a proven function, in classes
  with five or more, 332 of 424 neighbours stand so, where chance gives half. So the place of a member bounds the first
  letters of its name. That helps to choose between names that the code supports, and to doubt one that stands alone out of
  order; it proves none. Some classes do not follow it, and what a later version added can stand anywhere.
- A member that an array or a base class explains is no member of its own. Three members in a row that are always used
  together are most likely a small class, such as a point or a range.
- The compiler aligns members itself. A `char m_unknown[3]` in front of an `int` is only right in a class that is read from a
  file as one block, between `#pragma pack`.
- `mutable` is a member that a function with `const` in the debug map writes.

## Members without a meaning

| Case | Declaration |
| --- | --- |
| nothing in the program names it, only the constructor or the size shows it | `m_unknown_e1`, by its place, with `Dead in retail (never used)` or `(never read)` |
| the bytes stand in a file and nobody looks at them | the same, and the comment says what the files have there |
| a value is used and its meaning is open | the neutral name, and a row in [unresolved data fields](../todos/unresolved-data-fields.md) |

A guess that only sounds right stays out. Before you leave a member without a name, look at the same place in the
[Chinese edition](../matching/second-target.md) and in the Mac version, at the values in saved games and maps, and at the
order: members that belong together stand together.

## How to search

```sh
homm4 debt --sites placeholder
git grep -nE "m_(unknown|unused)_" include src
homm4 sema shape ADDRESS        # the calls of the debug build: getters that name a member
```

On 25 December 2026 no place was open. 145 names without a meaning stay, most of them effects of artifacts and kinds of damage
that the game counts and never uses.
[Reconstruction debt](../todos/reconstruction_debt.md) has the numbers of the last round.
