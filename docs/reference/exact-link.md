# The exact link

`homm4 link --exact` links the objects of the last `homm4 link` a second time, and there a copy of LINK is told what only chance
decided in the original. This is the link that gives the byte-identical executable. `homm4 link` is the stock LINK, which gets
nothing but our objects; [Match scores](../scores.md) measures both.

## Campaign editor

The editor has its own independent tables under `config/exact/editor/`. To measure a change after building the editor, run

```sh
homm4 --image editor link
homm4 --image editor link --exact --write
homm4 --image editor link-diff --image build/editor/link/exact --shifts 10
```

Both links need the [pinned editor](editor-libraries.md) for Objective Toolkit and Foundation.
The first command runs stock LINK. The second uses the same objects and resources, records the decisions
and links again. Omit `--write` to try the recorded decisions unchanged. The last command checks the resulting
executable against the original. The editor still has differences. In particular, `--exact` selects the link
method and only the comparison shows whether all the bytes match. Check the [editor's section order](../todos/order-of-sections.editor.md)
for decisions that better source evidence could remove.

## How the tables work

Two things decided bytes of the original that no source says: which of several equal functions LINK kept, and where the memory
of the compiler happened to lie when it wrote an object. The tables of this link are the list of that. One kind, `bss`, tells what a
source does say, but only by names and numbers that left no other trace. Nothing else belongs into them:

- **Structure that is recovered goes into the source and shortens the table.** The order of definitions, the first use of an
  inline function, a header that names a class earlier, the order of two classes in a header: each of these has a witness
  somewhere, and when it is found a row goes away.
- **A line that only fits the bytes goes into the table, not into the source.** A header that the source does not need, a class
  named once more, names that nobody uses: they say nothing about the original, so the source does not carry them.

Where a byte is still wrong in the exact link, the cause is in an object and not in an order. And [each decision that is
told](../todos/order-of-sections.md) is still a question to the source.

One thing is told before the link, to the compiler: [how many names stood in front](names-in-front.md) of the few units in which a
function depends on it. That table has a command of its own and lies beside these.

## What it does

It works on copies in `build/link/exact`, of the objects, of the runtime's libraries and of LINK.EXE. Only the tables of the
objects change in them, and for the kind `mark` one byte of their data. LINK merges, lays out, pads and fills in the addresses as
always. Without any decision the image is the one of the stock link, byte for byte.

| Kind | What is told | How | What has to be found to drop it |
| --- | --- | --- | --- |
| `fold` | which one of several equal functions stays, where LINK alone keeps another one | the section of the copy that the original kept gets 0xFF00 as its number of source lines, and the copy of LINK moves such a function in front of the others of its length when it has sorted its list. Where [equal functions lead to equal ones](#functions-that-lead-to-equal-functions), 0xFFFF and the numbers below it give a whole order | every function that LINK saw in the original and dropped: one more or fewer changes the choice everywhere ([objects by compiler](linked-objects.md)) |
| `checksum` | which equal adjustors become one | they get the address in the original as checksum: one place, one number. LINK merges only what has the same checksum, and that of an adjustor depends on the one behind it | the order of the adjustors in `adventure_ai`, `actor` and their neighbours, which follows from the keys of the classes ([the last step](../todos/last-step.md)) |
| `text` | the order of the functions in an object | the sections of the object are written in another order, a function together with its exception parts; a row moves a block of functions that stand side by side in ours and in the original | in the source of the unit: where a function is defined, and where an inline one is needed first |
| `data` | the order of strings, tables, type information and the records of `throw` | the same | mostly the same, since these follow the functions that need them; for type information the keys of the classes |
| `bss` | where an uninitialized variable stands inside its object | the symbol of the variable [gets the offset](#uninitialized-variables) that the original has, and the section its length; common symbols change places in the table of names | in the source: the names of the variables, and the declarations in front of the unit ([the law](../matching/README.md#what-bss-says)) |
| `mark` | which class of a unit is called ambiguous in its descriptor `??_R3` | **a byte of the object's data is changed, no order**: the attributes of the descriptor in the copy get the original's value | nothing in the source: the compiler gives the mark to the class whose record lay lowest in its memory, and where that memory lies is chance ([the law](../matching/README.md#what-the-order-of-code-and-data-says)) |

`homm4 link --exact fold,text` takes only some of them.

`mark` is the one kind that touches what the compiler wrote, so it is kept apart from the others: one dword in the type
information of a class, 1 or 5, in the copy of the object that the link reads. No code, no table of functions and no string is
changed by it, and the object of the build stays as it is.

What shortens each table: `text` and `data` shrink with every recovered order in a source or a header; `bss` with every recovered name
of a variable, and with every header that brings the numbers of the guards to those of the original; `checksum` follows the
order of the adjustors; `mark` and the type information that follows the keys of the classes stay as long as the place of the
compiler's memory is not known. `fold` has a row only for a choice that the stock LINK gets wrong, so a row goes away when a
function comes to stand where it belongs; it ends only if GameSpy's library is found as the developers had it. LINK chose with the whole
list in hand, and four files of that library, whose functions stood in the list and were dropped, are unknown. Until then the choice
among equal functions stays told, as in Heroes III.

## Uninitialized variables

How the objects of Visual C++ 6.0 carry them, read from all objects of the editor on 30 December 2026:

- **The unit's own variables** stand in one section `.bss` that LINK always takes, if the unit has any: globals, statics, the static
  variables of its ordinary functions, and the guard `$S30` of one byte that says whether such a variable has been made. The section
  has no bytes, only a length. Each variable is a symbol with an offset.
- **The static members of class templates** have a section `.bss` each, which LINK takes once from all objects. Those move with the kind
  `data`, like any other section.
- **The static variables of inline functions, and their guards** `??_B`, are mostly common symbols: no section, only a name and a
  length. LINK places them behind the sections of all objects and of the libraries, in the reverse of the order in which it met them: the
  last object first, and in an object the last name of its table first. So it is with all that the units of the editor bring.
- **The code names each variable by its own symbol.** 12,515 relocations of the editor's objects lead into a `.bss`, and none
  names the section. 4,036 have a number in the field, which counts from the start of the variable. So nothing in the code depends on where the
  compiler put a variable, and to move one the symbol gets another offset.
- A class or a number of 8 bytes or more begins at a multiple of 8, smaller ones and an array of them at one of 4, a `char` or a `bool`
  anywhere. The section has the largest alignment of its variables, and there is no padding behind the last one.

The order is the compiler's: [a hash of the names](../matching/README.md#what-bss-says). A guard's number counts what was declared in front
of it, so one declaration more in a header can put it elsewhere. A single variable at another place moves all variables behind it, and if
the length changes, everything behind the unit. In the editor that was nearly all that differed.

[`homm4.build.bss`](../../scripts/homm4/build/bss.py) makes the table. Each function and table of ours that has a place in the original says
where a variable stands there: the field of the same instruction, less the number in ours. The section of a unit begins where LINK's
rule puts it. What nothing refers to that LINK kept, like the static of a function that nobody calls, has no place there that anything
could show. It has no row and keeps its offset, also where another variable stands now. The command says how many these are.

A row is needed for each variable whose offset differs, also for those that only make room. [The page](../todos/order-of-sections.editor.md#uninitialized-variables)
lists by unit those that leave the order: these are the questions to the source.

**Two things the kind does not hide.** It says so when more bytes stand between two objects than LINK's rule explains: variables without a
place stand in another order there and leave more room between them, or the original has one that ours lacks. The table then gives the
section the original's length, so that the rest can be compared, and the page names the unit. And it leaves a section alone that does not
begin at a multiple of its alignment there, since the original's variables have other types: that is how the count and the table of
`editor_adv_object_type_factory` were found to be two variables and not a struct.

The game needs no row: all its variables stand where the original has them. All but two of its units were compiled with a precompiled
header, and there the order of `.bss` is that of the first use, which the source shows.

## The same link in the source branch

The exact build of [the source branch](../tooling/clean-source.md) ends with this link, by the same code. What writes the copies
of the objects, of the runtime's two libraries and of LINK is [homm4.core.exact_link](../../scripts/homm4/core/exact_link.py);
`homm4 link --exact` calls it for `build/link/exact`, and the branch has the file as `tools/heroes4/exact_link.py`, called where its
CMake build links the game. `homm4 clean` copies the tables of the game with the columns that the link reads. So a table made again here
is the branch's table after the next `homm4 clean`, and the two links cannot differ in what they tell LINK.

Checked on 27 December 2026 with the objects of the exact link of that day: the branch's own step wrote the same 243 copies, the
same libraries and the same LINK, byte for byte, and a link through the branch's wrapper gave the same image.

## Its tables

`config/exact` holds names and addresses, no code: `fold.tsv`, `checksum.tsv`, `order.tsv` and `mark.tsv`, and `turn.tsv` and `bss.tsv`
where they are needed. All are generated, and `homm4 link --exact --write` makes them again from the objects of the last build. It links
once, and a second time only if the order inside some object is another one than before. Every change of a source can make a decision wrong. So the command says which
ones are in doubt:

- **stale**: the object has no such function or table any more. The decision is left out.
- **not needed**: the thing stands there by itself. For a choice among equal functions the command never writes such a row (see
  below), and an old one does not show, since LINK's map lacks
  the static functions that it merged; only making the tables again drops such a row.
- **stands at another address**: the decision had no effect, or something in front of it has another length.

`mark.tsv` has the descriptors (`??_R3`) of classes with a base twice whose attributes in our object are not the original's, with
both values. `config/retail/marks.tsv`, which the same command writes, lists all such descriptors and the unit whose copy the
original has; `homm4 build --fast` compares them and names each that differs. A mark that differs does not say that the source
is wrong: it turns with where the compiler's memory lies, and one name more in front of a class is enough.

An adjustor that LINK merged with an equal one has no place of its own in the original. The compiler writes the adjustors of a class
as one block, in one fixed order, so such a one keeps its place inside the block of its class and only whole blocks move; its row
in `order.tsv` has 0x0 as address. Where the stock image has merged two functions that the original keeps apart, the place of each
is read from the virtual tables in the objects, slot for slot.

`--write` needs the name of every function of the original, so it refuses when a unit has an object and no claims: places that it
would guess from the neighbours give rows that do not come true.

[The order inside the objects](../todos/order-of-sections.md) is the third table by unit, with undecorated names and a likely
cause for each line. The same command writes it.

Where the choice comes from, for `fold`: of the copies in one unit the one with which the most functions of the unit stand in
the original's order; if several fit, one whose name the tables of the original's functions have, and then the first of ours.
This names a copy that can have been kept. It does not prove that LINK kept that one. An object of the runtime may have no
other function in the program. There the last stock link helps: the copy that it kept is the right one if it stands between the
same two functions as in the original, and is not if it stands between others.

## What it does not prove

- **The decisions are not explained.** They say what the original's order is, not why.
- **One number is told**: the one object of [Miles](../../vendor/miles-6.1c/README.md) came from a later compiler. Ours writes the same
  code, and the object gets the maker's number for the Rich header.
- **Placeholders stand for GameSpy's library** ([levers.md](../cleanup/levers.md#placeholders-of-the-link)). SmartHeap has none:
  LIB gets its objects as the compiler wrote them.

## The change to LINK

LINK 6.00.8447 sorts the functions by length and number of relocations with the `qsort` of MSVCRT.DLL, and of what is equal in
both the first one stays. That sort does not keep the order of equal entries. The copy sorts in the same way, with LINK's own
comparison: where LINK calls `qsort` for this list, the copy calls 134 bytes of ours, which stand in a fourth section behind
LINK's three. They call `qsort` as LINK does and then go through the list once: a function whose section has 0xFF00 lines or more
changes places with the one in front of it as long as that one has a lower number and LINK's comparison calls the two equal. So the
marked ones come to stand in front of the others of their length, the highest number first, and every other order is the one of
LINK's sort. Our objects have no line numbers; some of the runtime's do, so a number below 0xFF00 counts as none. With the mark on no function the image is the one of
the stock link.

That is why the table is short. A choice without a row comes out as in `homm4 link`, so a row is needed only where the stock LINK
keeps another copy than the original, and each row stands for itself: taking one out or putting one in changes no other choice.
Until 26 December 2026 the copy had another comparison instead, which sorted a marked function in front of an unmarked one. That
made the sort itself another one, a mark changed the choices of all functions of its length, and every choice needed its row.

## Functions that lead to equal functions

`jmp a` and `jmp b` are equal once LINK has made one function of `a` and `b`. LINK goes through its sorted list twice, and a function
takes in the later ones that are equal to it at that moment. So in a chain of such functions the order of the list decides how many
of them become one, and a mark on the copy that stays is not enough. The model of this, [`homm4.build.turns`](../../scripts/homm4/build/turns.py),
gives the same groups as LINK in both programs (29 December 2026): 3,796 functions of the editor and 5,260 of the game were merged.
It also knows that a function which leads to a static of its object is equal to nothing.

The editor has one case: the destructors of the 72 and 74 classes behind the names of the cut scenes, where each jumps to the ninth
one behind it. In the original two levels of the pictures became one and eight of the voices, in ours the voices stopped after
three levels and the unit was 0xe0 longer. `turn.tsv` holds the 13 functions that go in front of all others there, in their order.
`link --exact --write` looks for such an order when the groups are not the original's, and leaves out every function that is not needed.
Like the rows of `fold` it goes away when LINK sees the list of the original.

## Which rows the table needs

`homm4 link --exact --write` first finds, as before, the copy that the original kept for every place where several of ours are
equal. Then it asks which copy the stock LINK would keep, for the objects as they stand in the folder of this link, and writes a
row only where that is another one. [`homm4.build.chosen`](../../scripts/homm4/build/chosen.py) answers that without a link: it
makes LINK's list from the files of the folder (the objects of the command line, then the members of the libraries in the order
of LINK's search, with the names that an object asks for by `/include`) and sorts it as MSVCRT's `qsort` does. Another copy of the
same object counts as right only if nothing but further copies of it stands between the two: then the same bytes come to the
same address. If the model is ever wrong about a choice, the function stands at another address in the image, and
the command names it.

On 27 December 2026: 921 places with several copies, 543 rows, and the link with these 543 gave the image of all 921 byte for
byte.
