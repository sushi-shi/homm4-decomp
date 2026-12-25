# Is it the source, or a decision of the compiler?

`homm4 vc6 states TARGET...` takes the decisions of the second pass differently, one at a time, and looks whether the
function becomes the original's. It says what kind of thing the source lacks. It never says that a function is
finished: the same source gives the same decisions, on every machine and with SP4 as with SP5, so a decision that
differs always has a reason in the text.

**"More symbols in front" means first of all an include that the unit lacks, and the numbers of 2002 name it.** An example:
`t_spell_anti_magic::ai_weight` calls two functions in an order that asked for 2,364 symbols more in front. The constants of its
unit stood 3 numbers later in 2002 than ours ([what the numbers of `_$E` say](../matching/README.md#what-the-numbers-of-_e-say)).
`army.h` in its alphabetical place gives the 3 numbers and the order of the two calls. So before a register or an order is
looked at: does the unit have the numbers of 2002? If not, which header gives them, and does it give the function's code too? One
witness alone fits many headers.

```
0x00577ba0  one       29.41%  100.00%  battlefield                  t_battlefield::open_gate  (9 runs)
    site      a call of t_battlefield::mark_gate at line 6
```

| Found | Meaning |
|---|---|
| `unit` | what stands in front of the function in its unit decides; nothing in the function differs |
| `one` | one decision differs, and all other differences follow from it |
| `some` | two or more differ |
| `source` | no decision that the tool knows brings the original; the line shows where the first difference is that stays |

## What it can change

`tools/vc6/shim.c` reads the lines of the file that `VC6_FORCE` names: function, kind and two numbers.

| Kind | The decision | What in the source turns it |
|---|---|---|
| `cost` | so many tuples more or fewer in the function: the budget of its calls | a statement, a getter, a type: the tables in [inliner.md](inliner.md) |
| `site` | one call is copied, or stays a call | the cost of the callee, or an inline call more or fewer in front |
| `color` | the register of a group | whatever makes its priority or its costs: see `homm4 vc6 registers` |
| `priority`, `place` | which of two groups gets its register first | a reference more or fewer, a shorter life, the block that sets the value last |
| `turn` | whose turn it is, EAX, ECX or EDX | a direct read takes a turn, the result of a getter takes none |
| `taken` | the register of a value that is taken out of an instruction | the registers that the code behind it uses |
| `first`, `exchange` | the order of the values and of the places in the frame | size, references, and which one is used last |
| `operands` | the order of the operands of one operation | which of two variables the function mentions first; a function or an expression more in front |
| `end`, `fall`, `exit` | equal ends are joined, an exit is copied | the size of the block, and the function in front of this one |
| `before` | the function in front has the other kind of frame | its exception states, or its order in the unit |
| `phase` | a condition that is known from the start is taken out sooner or later | whether the function is the first of its unit |
| `symbols` | so many symbols more in front of the function | the headers |

## How it searches

It compiles one function alone, behind the one that stands in front of it, from the files that the first pass left
(`VC6_FEED`). A compile takes less than half a second. When this does not give the object of the whole unit, it compiles
the whole unit each time.

The calls come first: the rules of the inline pass say which change gives those of the original. Then it tries each
decision that `homm4 vc6 registers` sees to differ, keeps the few states that are nearest to the original, and goes on
from them, up to ten decisions deep and 300 compiles. Results are kept in `build/vc6/states/`, by the unit's source and
by the tool. A large function takes minutes: with `--seconds 50` the command stops then, and the next one goes on from there.

## Limits

- **`source` is an answer about the tool too.** The control takes a function that matches, breaks one decision in it, and
  lets the tool look for the way back. In 39 functions of nine units 134 breaks changed the code, and the tool undid 131
  of them:

  | Kind | Undone | Kind | Undone |
  |---|---|---|---|
  | `color` | 20 of 20 | `exchange` | 18 of 19 |
  | `turn` | 20 of 20 | `first` | 16 of 17 |
  | `taken` | 19 of 19 | `cost` | 9 of 10 |
  | `priority` | 12 of 12 | `operands` | 5 of 5 |
  | `exit` | 11 of 11 | `end` | 1 of 1 |

  `fall`, `before`, `phase` and `symbols` have no control, and `end` hardly one. The functions had 300 to 1500 bytes. With
  two decisions of different kinds broken at once the tool undid 64 of 68 pairs, in 24 functions of six units. The four that it
  answered with `source` had a `cost`, a `priority` or a `turn` broken together with a register.
- When much code moved, a register is compared with that of another instruction, and the first step goes astray.
- A `cost` says how many tuples, not which. A range that begins above 100 is hardly one statement.
- What it forces is no evidence for a source. An object made this way is thrown away, and no function counts as matched by it.
