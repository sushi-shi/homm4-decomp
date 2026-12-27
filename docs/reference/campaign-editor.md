# The campaign editor

`campaign_editor.exe` of Complete 3.0 (4,513,792 bytes, linked on 20 December 2002) is the second program of this repository:
`homm4 --image editor`. One program edits maps and campaigns. It was compiled by the game's compiler with `/O2 /GX /GR /MT /Gr`
and linked with zlib, the Stingray Objective Toolkit, the C runtime and static MFC. No map names its functions.

Its own sources go to `src/campaign_editor/` and `include/campaign_editor/`. The 102 units that it shares with the game stay once in
`src/game` and are compiled twice.

## How big it is

Own code stands from `0x401000` to `0x64ccf0`: 14,102 functions, 2,302,810 bytes. Behind it stand zlib (`0x64ccf0`), a part of MFC,
the runtime (`0x66026d`), the toolkit (`0x68007a`), the rest of MFC, and from `0x6df9c0` the code of the exception handlers.

| | functions | bytes |
|:--|--:|--:|
| shared with the game | 3,199 | 727,157 |
| ... our source gives it byte for byte with the editor's flags | 2,019 | 645,100 |
| ... the same code as a function of the game (short ones, initializers) | 1,119 | 69,896 |
| ... like a function of the game, not yet shown equal | 61 | 12,161 |
| the editor's alone | 10,903 | 1,575,653 |
| ... ordinary functions: the work that is new | 5,199 | 971,816 |
| ... copies of templates, in 775 different bodies | 2,826 | 437,893 |
| ... made by the compiler: 1,920 initializers with what they build and destroy, 537 deleting destructors, 421 thunks | 2,878 | 165,944 |

640 of the 2,019 functions (357 KB) differ from the game's own code only through `/Gr`: the editor kept that flag, and the game
dropped it with 2.2. "Copy of a template" is judged by the class (a template's table holds the function) or by a body that stands
three times and more; an inline function that stands once counts as ordinary. The handlers' code behind `0x6df9c0` is not
attributed to functions yet (4,999 registration stubs and 15,958 funclets in the whole program).

Nothing of the editor's own code is identical with the Heroes III editors. What both have is MFC, the runtime, zlib and the C++
library's templates (1,555 equal bodies in the editor of 1.1, 1,393 of them in MFC and the runtime). Near relatives are the file
buffer over a `CFile`, the gzip filters and the copy-on-write pointer.

## The objects

[`config/retail/editor/link-order.tsv`](../../config/retail/editor/link-order.tsv) has 308 objects in the order of the link, which
is the order of their names, as in the game. The executable's own count of objects of this compiler is 316, so eight left no code
or cannot be told from a neighbour.

| objects | basis | what names them |
|--:|:--|:--|
| 102 | `name` | units of the game: their ordinary functions are found |
| 58 | `class` | a class of an unnamed namespace has the path of its file in the type information |
| 80 | `ours` | our name: the main class of the object without `t_`, between its neighbours in the alphabet |
| 68 | `-` | nothing; 13 of them are one initializer of 32 bytes: a file of which LINK kept nothing else |

The posts between objects are the initializers of `<locale>`'s template statics: every object that reads the header has one behind
its first round of functions, and the table of initializers lists them in the order of the link. What an object still needs from
templates stands behind its post; the next object begins where the names change, or where nothing of the object in front needs a
function any more. A border inside such a stretch can be wrong by a few functions of templates.

A function names its object when it can stand nowhere else: it sets the table of a class of an unnamed namespace, it is an
ordinary function of a shared unit, it defines a virtual function of a class, it is a constructor or destructor of the most
derived class whose table it sets, or a message map of the class names it as a handler. Each object without a path takes one of
its classes so that all names rise and the votes are greatest.

## The names

[`config/symbols/editor/functions.tsv`](../../config/symbols/editor/functions.tsv) has every function of the own code with its
object, its kind and, for 9,137 of 14,102, a name and what proves it.

| functions | proof |
|--:|:--|
| 4,448 | type information |
| 3,172 | shared with the game |
| 799 | the table of initializers |
| 384 | a thunk |
| 334 | message map |

- **Shared with the game**: the decorated name of the game's function.
- **Type information**: the class is the one that defines the function, that is the base of all classes whose tables hold it. The
  member has MFC's own name where the slot is one of MFC's (read from the tables of `NAFXCW.LIB`, so `OnInitDialog`,
  `DoDataExchange`, `PreTranslateMessage`), the game's name where the game has the class, and `virtual_<slot>` where neither says
  it. A function that sets the table of a class and that a deleting destructor calls is the destructor.
- **Message map**: the class and the message are the map's; the handler's name is ours (`on_<message>`, `on_<control>_clicked`,
  with the text key of the control where a dialog resource gives one).
- A name that is ours says so in the proof. Tier A is proved, B strong, C likely, as in the game's table.

## The groups of objects

| group | objects | functions | bytes | ordinary, editor only | bytes | copies of templates, editor only | bytes | shared with the game | bytes |
|:--|--:|--:|--:|--:|--:|--:|--:|--:|--:|
| 1 small own objects without templates (taken out of the groups below) | 74 | 1,330 | 165,218 | 762 | 110,934 | 109 | 28,305 | 67 | 5,862 |
| common bases and controls | 2 | 39 | 8,430 | 27 | 6,485 | 6 | 1,754 | 2 | 62 |
| dialogs | 15 | 1,463 | 302,928 | 964 | 239,513 | 293 | 54,318 | 41 | 3,737 |
| the editor's map objects | 24 | 2,569 | 319,577 | 1,306 | 214,487 | 854 | 90,961 | 32 | 2,162 |
| map window, its tools and palettes | 13 | 1,101 | 190,329 | 734 | 150,025 | 191 | 32,829 | 63 | 4,300 |
| program, document and frames | 4 | 1,745 | 194,121 | 350 | 79,792 | 63 | 6,663 | 35 | 2,639 |
| script editor | 6 | 2,124 | 303,883 | 709 | 97,415 | 1,189 | 193,876 | 7 | 1,007 |
| without a name | 68 | 794 | 126,582 | 298 | 72,669 | 103 | 27,047 | 136 | 19,752 |
| the 102 units shared with the game | 102 | 2,937 | 691,742 | 49 | 496 | 18 | 2,140 | 2,816 | 687,636 |
| all | 308 | 14,102 | 2,302,810 | 5,199 | 971,816 | 2,826 | 437,893 | 3,199 | 727,157 |

The first row takes the small objects (at most 80 functions, at most 4 KB of ordinary code, hardly a template) out of the groups
below it. [The order in which to match them](../todos/editor.md) lists every object.
