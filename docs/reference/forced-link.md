# The forced link

`homm4 link --forced` links the objects of the last `homm4 link` a second time, and there a copy of LINK is told what the original
decided. It is an option for as long as the source does not give these decisions by itself, and it goes away then. The link that
counts is `homm4 link`: the stock LINK, which gets nothing but our objects. README.md measures that one first.

It shows two things that the stock link cannot show. Where a byte is still wrong in the forced link, the cause is in an object and
not in the order. And [each decision that is needed](../todos/order-of-sections.md) is a question to the source.

## What it does

It works on copies in `build/link/forced`, of the objects, of the runtime's libraries and of LINK.EXE. Only the tables of the
objects change in them. LINK merges, lays out, pads and fills in the addresses as always. Without any decision the image is the one
of the stock link, byte for byte.

| Kind | What is told | How | What has to be found to drop it |
| --- | --- | --- | --- |
| `fold` | which one of several equal functions stays | the section of the copy that the original kept gets 0xFFFF as its number of source lines, and the copy of LINK looks at that number where its own comparison finds two functions equal | every function that LINK saw in the original and dropped: one more or fewer changes the choice everywhere ([objects by compiler](linked-objects.md)) |
| `checksum` | which equal adjustors become one | they get the address in the original as checksum: one place, one number. LINK merges only what has the same checksum, and that of an adjustor depends on the one behind it | the order of the adjustors in `adventure_ai`, `actor` and their neighbours, which follows from the keys of the classes ([the last step](../todos/last-step.md)) |
| `text` | the order of the functions in an object | the sections of the object are written in another order, a function together with its exception parts | in the source of the unit: where a function is defined, and where an inline one is needed first |
| `data` | the order of strings, tables, type information and the records of `throw` | the same | mostly the same, since these follow the functions that need them; for type information the keys of the classes |

`homm4 link --forced fold,text` takes only some of them.

Three of the four have an end: `checksum`, `text` and `data` go away with the last changes of the source. `fold` has one only if
GameSpy's library is found as the developers had it. LINK chose with the whole list in hand, and four files of that library, whose
functions stood in the list and were dropped, are unknown. Until then the choice among equal functions stays told, as in Heroes III.

## Its tables

`config/forced` holds names and addresses, no code: `fold.tsv`, `checksum.tsv` and `order.tsv`. All three are generated, and
`homm4 link --forced --write` makes them again from the objects of the last build. It links once, and a second time only if the
order inside some object is another one than before. Every change of a source can make a decision wrong. So the command says which
ones are in doubt:

- **stale**: the object has no such function or table any more. The decision is left out.
- **not needed**: the thing stands there by itself. For a choice among equal functions this does not show, since LINK's map lacks
  the static functions that it merged; only making the tables again drops such a row.
- **stands at another address**: the decision had no effect, or something in front of it has another length.

No table can put right the mark of a class that has a base twice, since it is a byte inside a descriptor (`??_R3`). `homm4 build
--fast` compares these marks with the original's, by `config/retail/marks.tsv`, which the same command writes. A mark that differs
does not say that the source is wrong: it also turns with where the compiler's memory lies.

[The order inside the objects](../todos/order-of-sections.md) is the third table by unit, with undecorated names and a likely
cause for each line. The same command writes it.

Where the choice comes from, for `fold`: of the copies in one unit the one with which the most functions of the unit stand in
the original's order; if several fit, one whose name the tables of the original's functions have, and then the first of ours.
This names a copy that can have been kept. It does not prove that LINK kept that one. An object of the runtime may have no
other function in the program. There the last stock link helps: the copy that it kept is the right one if it stands between the
same two functions as in the original, and is not if it stands between others.

## What it does not prove

- **The decisions are not explained.** They say what the original's order is, not why.
- **It contains bytes of the original**, as the stock link does: those functions of SmartHeap whose
  [reconstructed source](../../vendor/smartheap-6.01/README.md) is not exact yet. `homm4 link` names them.
- **One number is told**: the one object of [Miles](../../vendor/miles-6.1c/README.md) came from a later compiler. Ours writes the same
  code, and the object gets the maker's number for the Rich header.
- **Placeholders stand for GameSpy's library** ([levers.md](../cleanup/levers.md#placeholders-of-the-link)). SmartHeap has none:
  LIB gets its objects as the compiler wrote them.

## The change to LINK

LINK 6.00.8447 sorts the functions by length and number of relocations with the `qsort` of MSVCRT.DLL, and of what is equal in
both the first one stays. That sort does not keep the order of equal entries. The comparison is a function of 144 bytes in
LINK.EXE. The command knows it by its SHA-256 and puts one of ours in its place, which compares the same two numbers and then
whether the number of lines is 0xFFFF. Our objects have no line numbers; some of the runtime's do, so any other number counts as
none. With the mark on no function the image stays the same, so the other comparison alone changes nothing.
