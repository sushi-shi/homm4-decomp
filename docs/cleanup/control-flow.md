# Control flow

The authors wrote plain statements: one thing in each line, conditions without side effects, an early `return` or `continue`
in place of deep nesting. What looks cleverer is most often a trace of the decompiler.

| Form | Rule |
| --- | --- |
| `goto` | none in game code, except where nothing else gives the code: look for a helper that returns, or a loop with `break` |
| assignment in a condition | put it in the line before. `while ((result = next()) != 0)` stays for a library that is written that way |
| comma operator | only in the head of a `for` with two counters |
| condition as a statement, `a && b();` | an `if` |
| `do ... while (0)` | none; a macro of the authors hides behind it, or nothing |
| `{ }` without a statement in front | the end of an object that must come before the next line, and only with a reason |
| `if (p != 0) delete p;` | `delete p;` does the test itself. If the code has it twice, it was written |

## Bare blocks

A block around some lines ends the life of the objects in it, and lets variables behind it use their place in the frame.
This is the most common trace of a function that the compiler expanded. So before you write one, look for that function:
`homm4 sema inlines` lists the helpers that fit, and `homm4 sema shape` the calls of the debug build. A block stays if the
destructor in it really has to run there and the debug build has it at the same place without a helper: a lock that ends
before the message goes out, a filter that writes its rest before the buffer is read.

`case` needs braces only for a variable of its own.

## Loops

`for (int i = 0; ...)` and `int i;` in front of the loop are both original;
[the page of the cleanup](README.md#two-forms-that-both-are-original) says how to tell them apart. A loop that runs
backwards is written `for (i = count; i-- > 0;)` or `for (i = count - 1; i >= 0; i--)`; the first form counts down before the
body, and the two give other code.

A list that loses an element while a loop runs over it goes on with what `erase` gives back: `i = list.erase(i);`, and `++i`
in the other branch.

## How to search

```sh
homm4 debt --sites goto
homm4 debt --sites "bare block"
homm4 debt --sites "assignment in a condition"
homm4 debt --sites "comma operator"
homm4 debt --sites "compiler expansion"
```

On 25 December 2026 one assignment in a condition was open. What stays: 4 `goto`, all in `draw_adventure_tile`, where they leave
two blocks and still count the light for the next column, which `continue` would not; 24 bare blocks; 3 assignments and 4
commas around zlib and in a macro of Miles; 9 expansions of the compiler, which the debug build has written out.
[Reconstruction debt](../todos/reconstruction_debt.md) has the numbers of the last round.
