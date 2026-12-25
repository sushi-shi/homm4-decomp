# Compiler warnings

A warning in reconstructed source means one of three things: we made a mistake, the game has the mistake, or the place is
right and only looks wrong. So each one is read once and gets a verdict.

```sh
homm4 debt --sites "warning of clang"      # what has no verdict yet
homm4 debt --kept "warning of clang"       # the others, each with its verdict
```

`homm4 debt` reads every source with clang and keeps the warnings that point to a mistake: a value that may be missing, a name
that hides another, a case that runs into the next, a pointer to a string that is gone, conditions without parentheses. One
check is ours, `integer-division`: a division of whole numbers whose result becomes a float, when the fraction is gone. The
verdicts are the rows `warning of clang:NAME` in [config/reviews/debt.tsv](../../config/reviews/debt.tsv). A verdict belongs to
the line it was given for. If the line changes, the place is open again.

## What the reading gave

None of them was a mistake of ours. The functions with these places are exact, so the game reads the same variable without a
value and hides the same name. The question left is what it does to a player:

| Place | What the game does |
| --- | --- |
| `t_artifact_value_visitor::visit_movement` | The computer weighs the compass and the logbook, which help at sea, by the land of the map |
| `t_combat_ai::get_zoc_change_weight` | The sum starts with the address of the target, so the computer sees next to no gain in freeing its creatures from an enemy that interferes with them |
| `get_combat_sound` | Actions without a case get the sound of another action |
| `t_os_file::open` | A mode without `r` and `w` opens the file with a random access |
| `t_threat_footprint` | Directions without a value, which nobody reads |
| `t_adv_shrine::ai_value`, `t_combat_creature::get_melee_effect` | A second variable of the same name takes the result, and it is lost |
| `t_artifact_value_visitor::visit_ability` | `a * b ? x : y` takes the product for the condition |
| `t_hero`, `t_adventure_ai` | A value is compared with one of another enum, and never agrees |
| `windows_game`, `WM_KEYUP` | A released key counts as a double click as well |
| `t_artifact_value_visitor::visit_growth` | The computer sees no worth in the parts of the Statue of Legion: 50 of 100 is 0 in whole numbers. No player sees it, because these artifacts were cut |
| `t_artifact_value_visitor::visit_combat` | The same for every shield and for armor below 200, which it divides by 200 |
| `t_artifact_value_visitor::visit_spell_list` | The same for every protection from spells: a part of the spells divided by all of them |
| `t_player`, growth of the creatures | The computer does not count the bonus of a noble |
| `t_abstract_combat_ai_action::set_weight` | A comparison with NaN says "equal" for every number, so the random part of what the computer does in combat is always 0 |
| `ai_give_artifact_to_army` | `remove(slot)` reaches the function that takes away creatures, which does nothing for a hero: a better artifact never replaces the one that is worn |

Each has a remark `Retail bug:` in the source. The other variables that clang calls uninitialized are read only behind the
test that set them (41 places), or in a case that cannot occur (20): the verdict then says why it cannot, such as the levels
in the table of the creatures or the walls of the nineteen castles.

No warning finds the last two. They came from three lists made once: comparisons with NaN, arguments whose type or name fits
another function or another parameter, and virtual functions that do nothing in one class of a family. The rest of the lists is
right.

## How we write

- **`&&` inside of `||` has parentheses.** What the authors wrote is not known: no assert of 2002 has both in one condition.
  The parentheses change no code. They are ours, for the reader.
- **A local that nobody reads says so.** `// Dead in retail (never read)` stands where the statement is dead. Where only the
  variable is, a plain word says what the statement is for: `// the parent keeps it` beside a new window, or
  `// only to get past it in the file`.
- **A case that runs into the next** has a comment in front of the next `case`, whether it is meant so or not.

## What is left out

- Signs, widths and float to int (about 1,000 places): the habit of the time. The types are proven by the names of 2002 or by
  the code, so there is nothing to choose.
- Parameters that nobody reads (about 1,500): most belong to virtual functions and handlers, whose signature is fixed.
- Assignments in a condition and the comma operator: they are kinds of `homm4 debt` with their own names.
- What clang cannot read: `homm4 debt --errors` lists the statements that it refuses and Visual C++ 6 accepts. A mistake in one
  of them is not found here.
