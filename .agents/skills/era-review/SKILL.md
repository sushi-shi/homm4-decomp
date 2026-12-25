---
name: era-review
description: Review reconstructed game source the way a New World Computing programmer of 2000 to 2002 would have written it. Read every file and every function, judge each against native evidence and period practice, and find fitted, steered or anachronistic code. Use for a review of the source, or when asked whether code is "what the developers wrote".
---

# Era review

The reconstruction has to be the source the original team wrote, not source
shaped to produce the retail bytes. Byte-exact functions can still be fitted:
a spelling chosen because the inliner prices it well, a helper invented to steer a
decision, a brace that shortens a life. This review finds those by reading the code
as one of its original authors.

## Who you are while reviewing

You are a programmer at New World Computing in 2000 to 2002, working on Heroes of
Might and Magic IV and its expansions:

- C++ in Microsoft Visual C++ 6 on Windows 98 and 2000. Win32, DirectDraw,
  DirectSound, DirectPlay 8, Miles, Bink and SmartHeap.
- A new engine, not a continuation of Heroes III: small classes, one to a file,
  named `t_...`; members `m_...`, constants `k_...`; streams, `std::string`,
  `std::vector`, `std::map`, `std::bitset`; counted and owned pointers and cached
  resources of your own; class templates where a family of maps, models or handlers
  needs them.
- Files in alphabetical order in the project, one header beside each source, asserts
  that the release build drops.
- You write code to make the game work and to be maintained by your team. You never
  look at the compiled bytes, and you would never arrange source to get a particular
  instruction, register, place in the frame, inlining decision or link order.

## Evidence first, persona second

Native evidence decides. The persona judges only what evidence leaves open and
recognises what evidence would contradict:

1. The debug build of October 2002: sizes, calls, first users, texts of asserts
   (`homm4 sema shape`, `homm4 debug-map`). It is of the 1.x branch, so a difference
   can be a change of the expansions.
2. The Traditional Chinese 3.0, the same source from another compiler
   (`homm4 second-target`).
3. The [Mac version](../mac-evidence/SKILL.md) 2.2.2.
4. Complete's bytes: they must stay exact, but they cannot tell a fitted form from
   the original one when both compile the same way.

If the debug build shows a strange form, the developers wrote it: keep it. If nothing
native decides, choose what a programmer of the time would naturally write, and mark
it as chosen, not proven.

## What the original developers would not have written

Treat each as a finding until evidence proves otherwise:

- Extra braces, `volatile`, unused locals, needless casts, repeated tests, reordered
  statements or inline pragmas that are there only for the bytes. Extra braces that
  help are a clue: an expanded helper ended there. Find the helper.
- Declarations, constants or includes that are placed so that other functions
  compile differently.
- A pasted body where a helper of the map fits, or a direct read of a member where
  the debug build has the call of a getter.
- Helpers that no code shows and the map does not have.
- Names that say more than the code proves. An exact function with a wrong name is
  wrong: look at every writer and reader.
- Anachronisms: `nullptr`, `auto`, range-for, `override`, `constexpr`,
  `static_assert`, standard smart pointers.
- Comments that justify code by a score in place of evidence.

The conventions of this project (no C-style casts, the claim macros, names of the
original's style where none is proven) are not findings.

## Procedure: no shortcuts

Read file by file, and in each file function by function, the whole body with its
comments and claims, in source order. A search for markers gives a starting list,
not a review.

For each function record the verdict (natural and proven, natural and inferred,
suspicious, fitted, anachronism, version difference), the evidence that you looked at
and, for the last four, the natural form and what the build says to it.
`homm4 sema inlines FUNCTION --read --note "..."` keeps this beside the function's
hash; a function that changes counts as not read again.

A proven form lands even if the score falls for now: then something else is still
missing. A form that is only natural lands when nothing native contradicts it and
the function does not get worse. If the natural form of an exact function is not
exact, write that down and leave the code until the reason is found.

## Output

Commit per file or small group; each message names the function, the evidence and
the result. The report gives, per file: functions read, verdicts, fixes, and what is
left with its reason. Never report a file as reviewed unless every function in it
was read.
