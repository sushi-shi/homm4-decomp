---
name: helper-placement
description: Decide whether a recovered HoMM4 helper belongs in a header or a source file, whether it was inline, and in which order it stood, using the first user in the debug map, the address order and VC6's copies across units. Use when restoring or moving shared helper definitions.
---

# Place a recovered helper

Read `AGENTS.md`. This skill answers **where the one body of a helper was visible to
its callers**. Keep the three routes apart, then weigh them together. Use the
[match](../match/SKILL.md) skill for the bytes of the callers.

## Route 1: the first user in the debug map

The debug build of October 2002 expanded nothing. The linker kept each inline function
from the first object that needed it, in the order of its first use there.
`config/symbols/shapes.tsv` holds these functions by unit.

- An inline function in another unit's object than its own stood in a header.
- `homm4 sema shape --helpers UNIT` names the inline functions that this unit needed
  first in the debug build and ours does not call. `config/inlines/lost.tsv` has the
  open ones.
- `homm4 sema inlines FUNCTION` lists the helpers whose text or distance fits a
  place in a function. That code looks alike is a weak witness; that the size and
  the calls of the debug build come out is a strong one.
- The texts of asserts in inline functions name their headers.

## Route 2: copies across units

Complete was compiled unit by unit. If VC6 put a copy of a helper into a caller of
another unit, that unit saw its body, so it stood in a header. A copy only inside of
the helper's own unit fits a source file as well. A call that stayed proves nothing
beyond a declaration. `homm4 vc6 predict-inline` lists every call and why it was
copied or not; `homm4 sema xref` lists the callers in the executable.

## Route 3: the order of the addresses

- Ordinary functions stand in the order of the source.
- Static, inline and template functions are written behind their first user, so
  their address does not give their place.
- A static function with a string or a real number of its own is written while the
  source is read, so the place of that constant tells where the function stood.
- The members of a class template stand in different rounds, by whether their
  bodies were in the class or behind it:
  [Where the bodies of a template stand](../../../docs/matching/README.md#where-the-bodies-of-a-template-stand).
- The linker folded ordinary functions only with ordinary ones, and inline or
  template functions only with their like. The copy that a call names therefore says
  which of the two it was: `config/retail/folds.tsv`.

`homm4 order UNIT` shows the functions that stand elsewhere than in the executable.
It needs the objects of all units.

## Decide and verify

Put the **one body** in the header if any route shows that another unit saw it,
otherwise in the source file, in the order that the addresses show. Write `inline`
only where the map or the order shows it; do not add it to force a copy. A helper
that the release build copied everywhere still belongs in the source.

If the map has the name, use it. If the code shows a helper and the map is silent,
it is a macro, or it came with the expansions; then choose a clear name, and do not
invent a helper that the code does not show. An uncertain place is no reason to
write the body out by hand: put it at the best supported place and move it when
better evidence comes.

Do not split, reorder or rename headers only to change a score. No second body, no
dummy call and no inline pragma.
