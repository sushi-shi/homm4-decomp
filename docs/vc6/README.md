# Visual C++ 6 from the inside

The game was built by one compiler, and when a function does not match, the question is often what that compiler
decided and why. `homm4 vc6` answers it from the compiler itself: from the data that its two passes hand over, and
from the running second pass.

```
 config/vc6/builds.toml     which DLLs, by hash
 config/vc6/names.tsv       names of places in them, what they mean, and their address in one build
        |
        |  the DLLs of the toolchains
        v
 homm4 vc6 places  ----->   build/vc6/<compiler>/places.tsv      the address of each name in each build
        |
        |  tools/vc6/shim.c
        v
 build/vc6/<compiler>/bin/  a copy of the compiler whose second pass tells what it does
        |
        |  the source of a unit
        v
 build/vc6/units/<unit>/    ilin ilgl ilsy ilex: what the first pass hands over
        |                   trace.txt, flow.txt, registers.txt, ranks.txt: what the second decides about calls,
        |                   about jumps, about registers and the frame, and about the order of operands
        |
        v
 homm4 vc6 cb, il           text
 homm4 vc6 predict-inline   text; reads our object and the original's code too
 homm4 vc6 flow             the same for equal ends of blocks and for exits
 homm4 vc6 registers        the same for registers and places in the frame
 homm4 vc6 symbols          text: how many symbols stood in front of the original's units
 homm4 vc6 states           takes one decision differently at a time and compares with the original: state-oracle.md
 homm4 vc6 check            the proof of all this, over every unit with source; check.json beside the traces
```

- **No tool holds an address.** It asks for a name, and a name without an address stops it. Documents cite names too;
  `homm4 vc6 disasm NAME` shows the code.
- **An address belongs to one file.** A DLL whose hash is not in `builds.toml` is refused.
- **Constants are read from the DLL**, not copied: a build in which one differs shows it.
- All names and knowledge come from our own copies of the compiler: from their code and from what they do.
  Compiler sources that leaked are no evidence here. Do not look for them, and do not use them.

## Places

`homm4 vc6 places` pairs the instructions of the reference build with those of each other build (the rules are in
`homm4.vc6.match`) and prints what it checked:

- every name has exactly one address, and no two names share one;
- a hook has the same bytes in both builds, except for addresses, and no branch leads into them;
- the internal compiler errors, which name a source file and a line in the DLL, were paired without looking at the
  names: each must stay in its file, and the lines of a file must keep their order.

To name another place, add a row to `names.tsv` with its address in the reference build.

## The two passes

`CL.EXE` loads `C1XX.DLL` (or `C1.DLL` for C) and then `C2.DLL` into its own process. The first writes four files into the
temporary folder, the second reads and deletes them:

| File | Holds |
|---|---|
| `ex` | every function as a list of tuples: an opcode and its operands |
| `gl` | the symbols; the record of a function holds the place of its tuples, its cost and its flags |
| `sy` | locals and parameters |
| `in` | initial values of data |

A precompiled header (`/Yc`, `/Yu`) keeps the four streams of its own functions and data in the `.pch`. The files of a unit
then hold only what is behind the header, and records with the flag 1 for the functions of the header that it uses. The
second pass reads both.

`homm4 vc6 il UNIT FUNCTION` shows the tuples of a function under its source lines.

- **The operands of each opcode stand in a table of the first pass**, a string of codes for each opcode. The reader uses
  the table of the DLL that wrote the file. The tables of SP3 and SP5 are equal.
- **The type operand differs.** SP3: kind in bits 0-3, size in bits 4-11, flags above. SP5: kind in bits 0-3, size in bits
  4-8, log2 of the alignment + 1 in bits 9-11, flags above. A structure of 32 bytes or more has the size 0 and its real
  size behind the code. A type with `__declspec(align)` takes a third byte; `C2.DLL` of SP5 refuses such types
  (C1600, unsupported data type), so none of the game's code has one.
- **The record of a function** (`readSymbolRecord`) says what it returns: the code of the type, a byte for the storage, the
  size. The size stands only there, so the code of a structure without a size has none behind it, unlike in an operand. Only a
  plain structure like `RECT` counts as itself. A class with a constructor, a destructor, an assignment, a virtual function, a base,
  a private member, or a member of such a class is returned in memory and counts as a pointer.
- **Do not use `/d1il` to keep the files of a C++ unit.** It works, but it moves the heap of the first pass, and with it the order
  of some data. The shim copies the files of an unchanged compile. `/d2il` and the like are not needed either: the shim
  puts saved files in place of new ones.

## The memory of the first pass

The pass never frees anything. All that it knows lies in one heap (`heaps`) that only grows. Large records, those of classes among them,
come from it directly. Small ones come from ten pools (`pools`), and a pool that is used up takes its next block from the end of the same heap:
up to the next boundary of a page, and one whole page behind it.

```
 pages     |               |               |               |
 heap   ...##########|bbbbbbbbbbbbbbbbbbbbbb|###|cccccccccccccc...
             records     block of a pool   records
```

So a request more moves everything behind it by its own size, and by another amount from the next new block of a pool on. A unit with a precompiled
header begins with a heap of its own at the boundary of a page. That makes the memory a simple sum: `tools/vc6/heap.c` calculates the
address of each class from the list of requests, and it is the compiler's own in every unit.

Two things depend on these addresses: the order in which type information and adjustors are written, and which class is called ambiguous.
What that means for matching stands in [A state of the compiler](../matching/README.md#a-state-of-the-compiler).

The heads of the pools are changed at 430 places, because the code that takes a few bytes is expanded everywhere. `homm4.vc6.memory` finds these
places in the DLL by what the instructions do, so no list of them is kept.

## Cost

The cost of a function is the number of its tuples, without those that only tell lines, files and warnings
(`4F`). The first pass counts them and writes the number into the record; the second reads it as a signed word.
Nothing else enters: not the size of the machine code, not loops, not the number of locals. `homm4 vc6 cb UNIT FUNCTION
--lines` shows what each source line adds.

An ordinary function is kept for inlining only when its cost is below `inlineSaveLimit` (175). A function that is declared
`inline`, defined in its class, `static`, or made from a template is kept at any size.

## The shim

`tools/vc6/shim.c` takes the place of `C2.DLL` in the copied toolchain and hands everything to the real one. For a trace it
changes the loaded DLL in memory: at a hook it writes a jump to a piece of code that saves the registers, calls a
handler, and runs the replaced instructions. It holds names only. The addresses and the bytes that must stand
there come from `places.tsv`, and other bytes stop the compile.

There are four traces. That of the inline pass is described in `homm4.vc6.trace`, which works out the same decisions from the
rules in [inliner.md](inliner.md). That of the passes over jumps belongs to `homm4.vc6.flow` and to [control-flow.md](control-flow.md),
that of registers and the frame to `homm4.vc6.allocation` and to [regalloc.md](regalloc.md), that of the ranks to
`homm4.vc6.symbols`.

What stands in front of a function counts in three ways, and each decides something else: [counters.md](counters.md).

Two variables of the environment change what it does. `VC6_FEED` names the files of an earlier first pass: the compiler in
`build/vc6/<compiler>/back/` has no first pass and starts from them. `VC6_FORCE` names a file with decisions to take
differently, for [state-oracle.md](state-oracle.md) alone. No object that is made this way leaves `build/vc6/`.

A second shim, `tools/vc6/memory.c`, stands in the place of `C1XX.DLL` in a copy of its own, `build/vc6/<compiler>/memory/`, and writes what
the first pass takes of its memory. `homm4 order --states` reads it. Both shims share `hook.h`.

`homm4 vc6 check` proves for each unit that the traced compiler makes the same object as the untouched one, that a
second pass fed with the saved files makes it too, that every counted cost is the recorded one, and that every
decision and budget of the inline pass, every decision about equal ends and exits, and every register and place in the frame
is the one that the rules give. As a control it leaves out an option (`-Gy`) once, and then the objects must differ.
What it finds about a unit is stored beside the traces. A changed source checks its own unit again, a changed rule or
place every unit; a difference is reported on every run until it is gone. `--fresh` ignores what is stored.
