---
name: mac-evidence
description: Read the PowerPC code of the Mac version as evidence for HoMM4 source structure that VC6 erases - order of statements, branches, named values, helper boundaries. Use when a function is open and the debug build of 2002 does not decide, or when choosing between spellings that compile identically under VC6.
---

# Mac evidence

Windows bytes remain the verdict (`AGENTS.md`). The Mac version is useful because
CodeWarrior keeps differences in the source that VC6 folds away. Read a difference
as a hypothesis about the original source, test it, and keep the Windows result in
view. Use [helper-placement](../helper-placement/SKILL.md) for where a helper lives
and [match](../match/SKILL.md) for the Windows loop.

It is version 2.2.2 of January 2003, one PowerPC program without symbols. It is
younger than the debug build of October 2002, and it has what that one lacks: the
network, the Coliseum, the passwords, the turn timer. It does not have the code that
came with 3.0. This repository has no command for it: use any PowerPC disassembler,
and pair a function by its strings, by the numbers that it compares with (the version
numbers of the saved games are the best), and by its neighbours. Say in the comment
which address you mean, and how sure the pair is.

## Which distinctions survive

| Source distinction | VC6 `/O2` | Mac |
| :-- | :-- | :-- |
| the order of independent statements | often lost | kept |
| two variables, or one that is set again | often lost | kept: each named object and each temporary has its own place in the frame |
| `if (!a) f(); if (!b) f();`, or one `if` with `\|\|` | joined | kept |
| a test that a helper repeats | lost | kept |
| the call of an empty function | lost | kept |
| the start of a counter: `i = k_first` or `i = 0` | lost | kept |
| the same function for `int`, `long` and `unsigned int` | folded | one function for each type |
| a value read by `get<T>()`, or into a named local by `>>` | lost | temporary, or local |
| a named local of a simple type | lost | lost |
| `!x` or `x == 0`, `const&` or value | lost | lost |

How the kept cases look in Mac code:

- **An empty function that is called** was switched off in the release: an assert or
  a check of the debug build. VC6 leaves no code, but it counts the call.
- **`lbz; clrlwi.`** instead of `lbz; cmplwi` is `a && !b` made into a `bool`.
- **`if (!f())`** turns the result round at once, before temporaries go. With
  `bool ok = f(); if (!ok)` the result is kept first.
- **A null test before `addi r,r,off`** is the cast to a second base, no statement.
- **A copy behind every `T x = f();`** is only CodeWarrior.
- Its linker drops unused functions, as Windows' does, but their strings stay in
  the data.

## Before trusting a pair

- A pair whose strings, calls and constants do not agree is no pair. Folding on
  Windows and other instances of a template lead to wrong ones.
- What CodeWarrior expands says nothing about what VC6 expands.
- A difference can belong to the version: ask the debug build and the code of
  Complete before you change a line.
- The Mac has the names of classes and enums in its type information, all of which
  our source has. It has no names of functions, members or constants.
