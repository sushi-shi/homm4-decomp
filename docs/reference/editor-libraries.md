# The libraries inside the campaign editor

`campaign_editor.exe` of Complete imports neither MFC nor the C runtime: both are linked in, with zlib, SmartHeap, a toolkit for
docking windows and toolbars, and Microsoft's HTML Help. Its own objects end at 0x24ccf0, the exception band starts at 0x2df9c0;
between them stand 601,296 bytes of libraries, almost a fifth of `.text`. All addresses here are RVAs.

`homm4 --image editor library-objects` finds the sections of Visual C++'s libraries there and prints the counts of this page;
[library-objects.tsv](../../config/retail/editor/library-objects.tsv) has them object by object, and
[library-zones.tsv](../../config/retail/editor/library-zones.tsv), kept by hand, names every stretch. The game's page of the same
kind is [linked-objects.md](linked-objects.md).

## What stands where

LINK lays down the sections named `.text` first, object by object in the order in which it took them, and behind them the
sections with a name of their own, sorted by that name. MFC gives most of its code such a name (`.text$AFX_CORE1`), so it stands in two
places.

| From | Library | Functions | Bytes of code | What it is |
| --- | --- | ---: | ---: | --- |
| 0x24ccf0 | zlib 1.1.3 | 54 | 22,244 | 11 objects in the game's order, without `compress` and `uncompr` |
| 0x252560 | HTML Help | 2 | 248 | `HtmlHelpA` of `htmlhelp.lib`, which loads `hhctrl.ocx` and calls its export 14 |
| 0x252660 | SmartHeap 6.01 | 143 | 23,314 | the game's functions and two more |
| 0x2585b0 | MFC, `.text` | 302 | 31,673 | `NAFXCW.LIB` |
| 0x260169 | C runtime | 565 | 82,824 | `LIBCMT.LIB` |
| 0x27461c | imports | 12 | 72 | jumps through the import table |
| 0x274664 | C++ runtime | 432 | 47,585 | `LIBCPMT.LIB` |
| 0x280045 | the toolkit | 2,023 | 241,012 | the classes `SEC*`, packed without padding as MFC is |
| 0x2baf37 | MFC, `.text` | 5 | 135 | `appmodul.obj` and `ppgpict.obj`, which only the toolkit asked for |
| 0x2bafbe | C runtime | 8 | 1,488 | `ungetwc`, `fgetwc`, `strtod`, `mbsicmp`, `_filwbuf`, `cfin`, asked for behind the toolkit |
| 0x2bb590 | the toolkit | 17 | 1,746 | `SECWndPlugIn` and `SECMemDC` of the namespace `stingray::foundation`, each function on a multiple of 16 |
| 0x2bbce0 | MFC, named sections | 1,741 | 146,646 | `.text$AFX_AUX` to `.text$AFX_PRINT` |
| 0x2df9c0 | | | | the exception band |

Together 5,304 functions and 598,987 bytes of code; the rest is padding.

## The objects by compiler

LINK counts in the Rich header how many objects it met of each compiler, also those of which it dropped every function.

| Compiler | Objects | With code in the program | What these objects are |
| --- | ---: | ---: | --- |
| 11/8966 | 316 | | the editor's own C++, Service Pack 5 |
| 11/8569 | 129 | 121 | MFC: all 233 objects of `NAFXCW.LIB` are stamped so |
| 10/8047 | 179 | 150 | the runtime in C: 145 of `LIBCMT.LIB`, 5 of `LIBCPMT.LIB` |
| 11/8047 | 28 | 26 | the runtime in C++: 14 and 12 |
| 14/7299 | 37 | 35 | the runtime in assembler |
| 12/7291 | 2 | | a second name of a runtime function, as all of `OLDNAMES.LIB` |
| 11/8447 | 48 | | C++ of another party: the toolkit |
| 10/8447 | 12 | 11 | zlib; the twelfth is not known |
| 0/0 | 106 | | without a compiler: SmartHeap (18 in the game), the objects of `UUID.LIB` with one identifier each, HTML Help |
| 1/0 | 622 | | one for each imported function |
| 19/8022, 19/8034 | 37, 21 | | import libraries |
| 6/1735 | 1 | | the resources |

The objects without code hold only data, or LINK dropped all their functions. Which they are is not yet counted: that
needs the data sections, or a model of LINK's search as the game has it.

## Microsoft's libraries are those of the toolchain

`NAFXCW.LIB`, `LIBCMT.LIB` and `LIBCPMT.LIB` of Visual C++ 6.0 Service Pack 5 are in the toolchain release of this project, in the
folders `mfc/LIB` and `lib`. Service Pack 4 has the same `NAFXCW.LIB`; the one of the first release is another file. Every code
section of the three libraries was held against the program with its relocated fields left out:

| Library | Objects with code here | Functions | Bytes | Of them found by their bytes alone |
| --- | ---: | ---: | ---: | ---: |
| `NAFXCW.LIB` | 121 | 2,047 | 176,682 | 1,360 |
| `LIBCMT.LIB` | 194 | 569 | 84,290 | 506 |
| `LIBCPMT.LIB` | 17 | 424 | 47,113 | 123 |

A function is found by its bytes when its section fits at one place of the program only. MFC's functions are sections of their
own, and a destructor of 28 bytes fits a hundred classes; such a one is taken where it stands between found sections of its own
object, in the object's order. So all of MFC's and the runtime's stretches are covered, except:

- **The toolkit's status bar, 10 functions and 1,241 bytes among MFC's named sections** (0x2cefe0 to 0x2cf341 and 0x2db7cc to
  0x2dbb42). The program has no class `CStatusBar`, `CControlBar` or `CToolBar`: the virtual tables with these functions belong to
  `SECStatusBar` and `SECStatusCmdUI`. The toolkit compiles MFC's source of the status bar anew for a class of its own that derives
  from `SECControlBar`, with MFC's section names. Most of its functions have the bytes of `barstat.obj`, so the table lists
  them under that name, and the ten that differ call into the toolkit. Small pieces of `bartool.obj`, `viewform.obj` and
  `winsplit.obj` inside the toolkit's stretch are the same kind: 25 functions, 981 bytes.
- **11 functions and 495 bytes of the runtime**: nine at the start of `LIBCPMT.LIB` (`_Xlen`, `_Xran` and the destructors of the
  exceptions, which the program has twice with the same bytes), `_Getcvt` or `_Getcoll` at its end, and one of 22 bytes in
  `LIBCMT.LIB`. Each fits a section of its library; the place alone does not say which.

The names of 2,887 relocations of the placed sections stand at one address each in the program. 44 stand at several: they
are functions of the same bytes that the place alone cannot tell apart, and the copies named above.

**What the toolchain release lacks for the editor** is `htmlhelp.lib` with `htmlhelp.h`, of Microsoft's HTML Help Workshop, and the
toolkit. Everything else that the editor's link needs of Microsoft is in it.

## zlib and SmartHeap are the game's

Each function of the game's zlib and SmartHeap objects was looked for in the editor, relocated fields left out.

- **zlib**: all 54 functions of the editor are the game's, in the game's order of objects: `deflate`, `crc32`, `inflate`, `zutil`,
  `adler32`, `trees`, `infblock`, `infcodes`, `inftrees`, `infutil`, `inffast`. The game has four more, which nothing in the
  editor calls: `deflateInit_`, `inflateInit_`, `compress` and `uncompress`.
- **SmartHeap**: 140 of the game's 141 functions are in the editor. The one that is not is the game's first, `shi_new`
  (110 bytes); in its place the editor has one of 115 bytes (0x252660) and two short ones (0x2526e0, 0x2526f0).

Both are units of [our source](../../vendor/README.md), so the editor's link takes them from there.

## What is not known

- The toolkit's name and version, its objects and their borders.
- Which 8 objects of MFC and 33 of the runtime the Rich header counts beyond those with code here.
- The twelfth C object of build 8447, and how the 106 objects without a compiler divide.
- The three functions of SmartHeap that the game does not have.
