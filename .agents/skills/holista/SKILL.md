---
name: holista
description: Give a HoMM4 function that is stuck to a second reader, who gets the evidence and not the conclusions, and try several changes as one model of the source. Use only when the ordinary matching loop has come to a stand, or when somebody asks for Holista.
---

# A second reader for a function that is stuck

The [match](../match/SKILL.md) skill changes one thing at a time and keeps what helps. That
ends where the source differs in two or three places at once: each change alone makes the
function worse, and each was put aside. This skill asks the question again from the start:
which whole function would the authors have written?

A function is stuck when `homm4 evidence` has been read, each difference has a name, and
several forms with a reason were built. A low score or a missing function is no reason.

## Two people, two tasks

- The **first** keeps the unit: builds, compares, commits.
- The **second** reads and writes candidates outside the source tree. This one builds
  nothing and claims no file.

The second gets the address, the whole output of `homm4 evidence`, the callers and the
callees, and our present text. The notes of what failed come later, and as measurements
("with this form the third call stays a call"), never as conclusions ("it is not a helper").
Whoever has heard the conclusion looks for the same thing again.

## Read the whole operation

Go from the entry to the last exit before looking at a single instruction: what the function
is for, who owns what, what is true at each step. Then ask of the present text:

- Does a neighbour do the same thing in another way? The authors copied from themselves.
- Is a life in the frame short, or a place used twice? A value that a helper returned ends
  there. Look for the helper, not for a brace.
- Is the interface right? `const`, a reference or a pointer, the type that comes back and a
  default change every caller, and nobody sees it in one function.
- Do the numbers of the debug build fit everywhere? A place with the right calls and three
  bytes too many is a difference in the text.

## Try the model, not its parts

Put the changes of the interface, the helper and the caller together if one idea explains
them, and build them as one. A candidate comes with:

1. what it explains, and what it leaves open;
2. what must come out if it is right: a call that stays, a distance in the debug build, a
   function of another unit that has to follow; and
3. what would refute it.

A form that failed alone counts again when the model around it has changed. A lower score on
the way is no refutation; a contradiction to the debug build, the layout or the behaviour is.

If many forms make the function exact and none leaves a trace in the debug build, exactness
says nothing about them. Then none goes in. Write down what is missing (what it costs, and
from which version on), and leave the function open.

The first measures every candidate, looks at the units that share the changed headers, and
reads CUR there and not only MAX. The candidates stay in `build/`; what goes into the
repository is the source that won, with its evidence, and a reading note for the rest.
