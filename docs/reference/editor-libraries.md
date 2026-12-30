# The libraries inside the campaign editor

`campaign_editor.exe` of Complete imports neither MFC nor the C runtime: both are linked in, with zlib, SmartHeap, a toolkit for
docking windows and toolbars, Microsoft's three-dimensional controls and its HTML Help. Its own objects end at 0x24ccf0, the exception band starts at 0x2df9c0;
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
| 0x2585b0 | MFC, `.text` | 303 | 31,672 | `NAFXCW.LIB` |
| 0x260169 | C runtime | 565 | 82,824 | `LIBCMT.LIB` |
| 0x27461c | imports | 12 | 72 | jumps through the import table |
| 0x274664 | C++ runtime | 434 | 47,585 | `LIBCPMT.LIB` |
| 0x280045 | the toolkit | 1,967 | 227,254 | the classes `SEC*`, packed without padding as MFC is: five bytes of padding in all |
| 0x2b7800 | 3D controls | 57 | 13,758 | `CTL3D32S.LIB`, which MFC asks for; one object |
| 0x2baf37 | MFC, `.text` | 6 | 135 | `appmodul.obj` and `ppgpict.obj`, which only the toolkit asked for |
| 0x2bafbe | C runtime | 8 | 1,488 | `ungetwc`, `fgetwc`, `strtod`, `mbsicmp`, `_filwbuf`, `cfin`, asked for behind the toolkit |
| 0x2bb590 | the toolkit | 17 | 1,746 | `SECWndPlugIn` and `SECMemDC` of the namespace `stingray::foundation`, each function on a multiple of 16 |
| 0x2bbce0 | MFC, named sections | 1,762 | 146,645 | `.text$AFX_AUX` to `.text$AFX_PRINT` |
| 0x2df9c0 | | | | the exception band |

Together 5,330 functions and 598,985 bytes of code; the rest is padding.

## The objects by compiler

LINK counts in the Rich header how many objects it met of each compiler, also those of which it dropped every function.
The rows stand in the order of meeting, the last one first. Ours is `homm4 --image editor link` of 29 December 2026: every count
and the order of the rows are the original's.

| Compiler | Objects | What these objects are |
| --- | ---: | --- |
| 12/7291 | 2 | a second name of a runtime function, as all of `OLDNAMES.LIB`: `stricmp` and `memicmp` |
| 11/8447 | 48 | C++ of another party: Objective Toolkit and Foundation |
| 19/8022 | 37 | `OLEAUT32.LIB`: 35 imports and two objects of the library itself |
| 11/8047 | 28 | the runtime in C++ |
| 14/7299 | 37 | the runtime in assembler |
| 10/8047 | 179 | the runtime in C |
| 11/8569 | 129 | MFC |
| 0/0 | 106 | without a compiler: HTML Help, 18 of SmartHeap, `CTL3D32S.LIB`, and of the SDK's older libraries the objects of `COMCTL32.LIB`, `OLEPRO32.LIB` and, with one identifier each, `UUID.LIB` |
| 1/0 | 622 | one for each imported function |
| 19/8034 | 21 | the import libraries, two objects for each of ten and one for all |
| 10/8447 | 12 | 11 of zlib and one of `UUID.LIB` |
| 11/8966 | 316 | the editor's own C++, Service Pack 5 |
| 6/1735 | 1 | the resources |

HTML Help's object is one without a compiler: Visual C++ 5.0 gives the same bytes as 6.0 with our source, and the count fits only
so. Of the 316 objects of the editor 315 left code or data. The last one left nothing, and `untraced_object.cpp` stands for it.

## Microsoft's libraries are those of the toolchain

`NAFXCW.LIB`, `LIBCMT.LIB`, `LIBCPMT.LIB` and `CTL3D32S.LIB` of Visual C++ 6.0 Service Pack 5 are in the toolchain release of this
project, in the folders `mfc/LIB` and `lib`. Service Pack 4 has the same `NAFXCW.LIB`; the one of the first release is another file. Every code
section of the four libraries was held against the program with its relocated fields left out:

| Library | Objects with code here | Functions | Bytes | Of them found by their bytes alone |
| --- | ---: | ---: | ---: | ---: |
| `NAFXCW.LIB` | 110 | 2,047 | 176,703 | 1,346 |
| `LIBCMT.LIB` | 197 | 569 | 84,312 | 503 |
| `LIBCPMT.LIB` | 19 | 434 | 47,585 | 123 |
| `CTL3D32S.LIB` | 1 | 57 | 13,758 | 55 |

A function is found by its bytes when its section fits at one place of the program only. MFC's functions are sections of their
own, and a destructor of 28 bytes fits a hundred classes. The order of loading tells those apart: it is known for all objects
([library-order.tsv](../../config/retail/editor/library-order.tsv), written by `link --order`), and with it
[the reader](../../scripts/homm4/census/loading.py) goes through each stretch from its start to its end. All of the C and the C++
runtime and of the 3D controls is read so, and of MFC everything except:

- **The toolkit's status bar, 10 functions and 1,241 bytes among MFC's named sections** (0x2cefe0 to 0x2cf341 and 0x2db7cc to
  0x2dbb42). The program has no class `CStatusBar` or `CToolBar`: the virtual tables with these functions belong to
  `SECStatusBar` and `SECStatusCmdUI`. The toolkit compiles MFC's source of the status bar anew for a class of its own that derives
  from `SECControlBar`, with MFC's section names. Most of its functions have the bytes of `barstat.obj`, so the table lists
  them under that name, and the ten that differ call into the toolkit. Small pieces of `bartool.obj`, `viewform.obj` and
  `winsplit.obj` inside the toolkit's stretch are the same kind: 25 functions, 981 bytes.

The names of 3,015 relocations of the placed sections stand at one address each in the program. 6 stand at several.

The toolchain release lacks HTML Help Workshop and the toolkit with its Foundation Library.
The editor uses our [declaration](../../include/htmlhelp.h) and the two functions we recovered from the
[linked HTML Help object](../../vendor/htmlhelp/htmlhelp.cpp). The first looks up ordinal 14 in the control.
The second reads the control's registered path. VC5 with `/O1 /Oy-` gives both bodies, including the
fallback to the bare file name and the failure path. Its data say more of the source: the two texts are arrays of constants (0x34dd18 and
0x34dd28, one section with an alignment of 8), and the three variables of `HtmlHelpA` stand 8 bytes apart (0x457a10, 0x457a18,
0x457a20) in 24 bytes. So three others stand between them. Our source gives them to `HtmlHelpW`, which Microsoft's header has, too,
and which LINK dropped.

## zlib and SmartHeap are the game's

Each function of the game's zlib and SmartHeap objects was looked for in the editor, relocated fields left out.

- **zlib**: all 54 functions of the editor are the game's, in the game's order of objects: `deflate`, `crc32`, `inflate`, `zutil`,
  `adler32`, `trees`, `infblock`, `infcodes`, `inftrees`, `infutil`, `inffast`. The game has four more, which nothing in the
  editor calls: `deflateInit_`, `inflateInit_`, `compress` and `uncompress`.
- **SmartHeap** shares 140 functions with the game. What operator new calls (0x252660), `AfxNewHandler` (0x2526e0) and
  `AfxSetNewHandler` (0x2526f0) are one object of a library that LINK searched first, the part of SmartHeap for programs with
  MFC: when no handler is left it throws MFC's `CMemoryException`, and the third function exchanges the handler in the module's
  thread state at offset 0x28. The names of the library (`shmfc.lib`) and of its object are ours.
- **The editor's own files ask for SmartHeap by name.** Two pointers, to `SmartHeap_malloc` and `SmartHeap_new`, stand in front of
  the data of all objects and once more behind those of `standard_c_file`, where the alphabet puts `stdafx`. SmartHeap's
  published header `smrtheap.h` declares both variables. So `stdafx.obj` is on LINK's line twice, once in front of all others.
  The game has the same with a C file.

The [editor manifest](../../config/units.editor.toml) builds all three libraries from [source](../../vendor/README.md).
The [link order](../../config/retail/editor/link-order.tsv) now follows the library boundaries above.
An earlier table counted the two HTML Help functions and the first three SmartHeap functions under zlib
and put the other 140 SmartHeap functions under MFC. All 199 functions now have their own units in the
editor's comparisons.

## The toolkit

**It is Stingray's Objective Toolkit 7.0, the Pro edition.** The program registers a window message under the
name `Stingray::WM_SYSCOMMANDEX`, two of the classes stand in the namespace `stingray::foundation`, and the others begin with
`SEC`. The product's name and the version are nowhere in the program: no text, no version resource of its own. The version follows
from what released DLLs of the toolkit show, which other programs of that time shipped, and from the maker's own pages of 2000 to 2002:

| Evidence | What it says |
| --- | --- |
| `SECWndPlugIn` stands in `stingray::foundation` | 7.0 or later: with 7.0 the Stingray Foundation Library replaced the older common library, where a released DLL of 6.1 has the class without a namespace |
| the sizes of 47 classes, from MFC's records in the program and in the DLLs | all as in a released DLL of 6.03; 7.1 has `SECCustomToolBar`, `SECMenuBar` and `SECMDIMenuBar` 4 bytes larger and `SECMultiDocTemplate` 16; 6.02 has `SECDockBar` and three more smaller |
| docking views, the scripted forms and Microsoft Agent are there | the Pro edition: the maker gave these to the plain edition only with 7.11, of September 2001 |
| the editor of March 2002 has the same 48 objects | not 8.0, which came in June 2002 |

A released DLL of 7.0.000 (June 2000) agrees with the editor: all 47 comparable classes have the expected sizes. It is not 7.01,
whose [headers](#the-toolkits-headers) make `SECCustomToolBar` 4 bytes larger, as 7.1 does. The second stretch,
with `SECWndPlugIn` and `SECMemDC`, is the Foundation Library that belongs to it, a library of its own, compiled for speed.

Compiler build 8447 is Visual C++ 6.0 with Service Pack 3, which the maker names as the least it supports; its installation offered
libraries built in advance, and the developers could build them themselves, since the toolkit is sold with its source. The Russian
Winds of War editor of April 2003 has no object of that build: there the library was built anew with the editor's compiler, and
its classes stand in the same order.

The released DLLs export their functions by number, as MFC's do, so they give no names of members. What they give is the
classes, the sizes and the virtual tables of each version.

**What the program has of it**: 1,984 functions and 229,000 bytes in the two stretches, half of them short (the median is 55
bytes, 686 are under 32), 69 over 500 bytes with a quarter of the code. 1,047 are virtual functions of its classes. The
editor's own code calls 70 of them directly, at 123 places; everything else is reached through virtual tables and message maps.

[toolkit-classes.tsv](../../config/retail/editor/toolkit-classes.tsv) lists the 104 classes: 99 with type information, 55
with the size of an object from MFC's record of `DECLARE_DYNAMIC`, each with its bases, the length of its virtual table and how many
of the table's functions are the toolkit's own.
[toolkit-virtuals.tsv](../../config/retail/editor/toolkit-virtuals.tsv) has the 4,308 slots of their virtual tables: 1,815 are
slots of an MFC class, named by MFC's own table in the library, and 2,481 are slots that the toolkit introduced, which have no
name in the program. Its resources came whole: 21 dialogs (toolbars, shortcut keys, workspaces, the
list of windows, a tip of the day, and those of parts such as scripted forms and Microsoft Agent) and 270 texts, numbered from
20526 and from 43004.

**Nine classes of the editor derive from it**:

| Class of the editor | Base | Size of the base | What it is |
| --- | --- | ---: | --- |
| `t_main_frame` | `SECWorkbook` | 524 | the main window with a tab for each open map |
| `t_child_frame` | `SECWorksheet` | 244 | the window of one map |
| `t_docking_frame`, `t_fixed_size_control_bar` | `SECControlBar` | 308 | windows that dock at a border |
| `t_dock_bar` | `SECDockBar` | 280 | the border they dock at |
| `t_mini_dock_frame_window` | `SECMiniDockFrameWnd` | 648 | the frame of a floating one |
| `t_dock_context` | `SECDockContext` | | dragging one |
| `t_adv_object_palette_group_window` | `SECShortcutBar` | 184 | the palette of objects, in groups |
| `t_adv_object_palette_group_listbox`, `t_adv_object_palette_listbox` | `SECListBoxEditor` | | the lists in it |

Beside these the editor creates the toolkit's toolbars, menu bar and status bar as they are.

## The Toolkit's headers

The editor's `stdafx.h` reads the Toolkit's own headers. They are the vendor's and not ours to publish, so they are in no branch of this
repository: `homm4 --image editor init` fetches them from where they are public and accepts only files with the digest of
`config/project.toml`, `[inputs.editor-3_0.headers]` ([fetched.py](../../scripts/homm4/core/fetched.py)).

No public place has the headers of 7.0 Pro. They are put together from three:

| From | What |
| --- | --- |
| the plain edition of 7.01, `_SEC_VER 0x0701`, Foundation `0x0103` | all files of `Toolkit` and `Foundation` |
| the Pro edition of 8.02, which keeps what the plain edition lacks in blocks `#ifdef OTPRO` | those blocks of `swinmdi.h` and `secopt.h`, and `smsgfilt.h`, `secres_pro.h` and `BWDef.h`, which defines `OTPRO` |
| a tree of Visual C++ 6.0 | `atlconv.h` and `atldef.h`, which MFC's `<afxconv.h>` reads and the service pack in our toolchain does not have |

**What proves them.** Every number below is of the program (30 December 2026):

| Compared | 7.01 as it is | put together |
| --- | --- | --- |
| sizes of objects, from MFC's records of `DECLARE_DYNAMIC` | wrong for `SECMDIFrameWnd` (344, the program has 396), `SECMDIChildWnd` (208 and 232), `SECCustomToolBar` (424 and 420) and the seven classes that derive from them | all 45 that these files declare are equal |
| virtual tables: how many places, and which class last replaced the function at each | the frames lack the Pro edition's functions (`SECWorkbook` has 102 places and not 107), and `SECListBaseC` has one too many | 3,745 places of 85 classes agree |
| message maps | `SECListBoxEditor` handles one message more | all agree |
| the editor's own functions | | 14,301 of 14,301 are exact, and the forced link is the original file |

With the other headers of 8.02's Pro edition, which nothing reads here, it is 4,070 places of 94 classes, and one size is wrong:
`SECMultiDocTemplate`, 16 bytes larger there as in 7.1.

**What 7.01 added** to the files that the editor reads: `SECCustomToolBar::m_nMaxBtnHeight` (the constructor at 0x6923ce sets two numbers
between the button maps and the buttons, not three), `SECListBaseC::OnSpaceKeyPressed` (slot 236) and
`SECListBoxEditor::OnEnable` (its message map has five rows). `without` in `config/project.toml` takes these three lines out. The DLLs of
7.0 and 7.1 say the same: they export 7,897 and 8,097 functions in the order of the objects, and compared by their code no other
function of a class in these files came between the two, only copies of MFC's templates. What leaves no trace in a DLL, an inline function, a typedef or an enumeration, can still be another one in 7.0.

**Which of them `stdafx.h` read** the program does not prove. `secall.h`, the vendor's header for all of the Toolkit, is out: it brings a
copy of `zlib.h`, and three sources with `stdafx.h` read the game's own through `compressed_filter.h`. So it was the headers of single
components, `ot_*.h`; ours are those of the five that the editor uses. [counters.md](../vc6/counters.md#the-headers-of-the-toolkit) has what the numbers of
names and guards say.

**What the headers do not declare**: the variable `secData` with the colors and sizes of the system, whose class they have, and the
function at 0x68c72e that moves a window by `DeferWindowPos`. The Toolkit's own sources name both, and the editor copied
`SECDockBar::CalcFixedLayout` from there. `secData` is the vendor's name: the published source of Eudora, built with 5.01, declares it. The
function's name is ours.

## The order of loading

LINK loads an object of a library for the first name that it needs of it, and what it loads goes to the end of `.text`, of the
tables of imports and of the Rich header. So the place of each object says which file first asked for it. This is what decides it here:

- **The command line**: `stdafx.obj`, the editor's objects, zlib, WINMM, HTML Help, SmartHeap's part for MFC, SmartHeap. The order of
  the rows in the Rich header shows it.
- **The directives in `stdafx.h`**: MFC's headers ask for `NAFXCW.LIB`, `LIBCMT.LIB` and the libraries of Windows, `<string>` for
  `LIBCPMT.LIB`, the toolkit's headers for Foundation and the toolkit. `OLDNAMES.LIB` comes last. LINK appends `CTL3D32S.LIB` when
  it meets the object of MFC that asks for it.
- **The order in which each object names things.** Visual C++ writes an object's functions as they are defined, and behind each one the
  names that it is the first to use, from its last use to its first; the functions of a virtual table from the last slot to the
  first. It writes the functions that LINK drops, too. So an ordinary function that its callers took in still shows
  in the order of the imports, and an `inline` one does not. `adv_object_listing_window_base`, `campaign_editor`,
  `disabled_check_listbox` and `dialog_template_data` have functions of this kind. `__alldiv`, which nothing calls, shows
  `color_sum` in the same way.
- **The directory functions** are `_chdir` and `_getcwd` in `t_directory_changer`: their objects stand between those that
  `hero_portrait` and `map_window` ask for, at 0x2620c0 and 0x262146. With the old names they would stand behind `strtod.obj`.

The order of loading can be read in full: the names of the imports stand in it, also across the libraries.
The order inside of an import table shows the dropped ones. LINK sorts all imports by the name of their DLL, with the `qsort` of
MSVCRT.DLL, which moves equal entries in a way that depends on the length of the list and on what stands where. With 21 more
imports behind those of the editor's own objects all 515 places of the 13 tables come out right, and with no other number.

## Linking the Stingray libraries

The Windows link requires the user's original `campaign_editor.exe`. Matching static
libraries for Objective Toolkit and Foundation are nowhere public. A DLL with
matching class sizes cannot supply this static link.

[The reader](../../scripts/homm4/build/stingray.py) verifies the executable against the
size and digest in `config/project.toml`, then stages `ot701.lib` and `sfl103.lib`, as the headers ask for them, under
`build/editor/link/` from the [16 section ranges](../../config/retail/editor/toolkit-sections.tsv).
These include the status bar code among the named MFC sections, exception handlers,
RTTI, static initializers and data. Two adjacent getters for OLE classes remain in MFC.
The ranges describe the grouped contributions, without assuming the boundaries of
the original 48 library objects.

LINK searches Foundation before Toolkit. The editor initially
has no references to Foundation, so its member waits for the second pass. On
the first pass, Toolkit adds references to MFC, the C runtime and Foundation.
This gives the [observed order](../../config/retail/editor/library-zones.tsv)
of Toolkit, CTL3D, the last MFC and C runtime members, then Foundation.
All 15 targets shared across the two archives have public symbols in the
archive that owns them.

**What the staged object asks for** decides which objects of MFC and of the runtime stand behind the toolkit.

- Its names stand in the order in which the compiler wrote them, by the rule above, read from the kept code and data. This alone
  puts the 33 imports that only the toolkit names into the original's order.
- What the dropped functions named stands in [toolkit-requests.tsv](../../config/retail/editor/toolkit-requests.tsv), with the
  evidence for each name. The program shows how many there were and what LINK loaded for them. The names come from the toolkit's own
  DLL of version 7.0, `OTP70as.dll`, which has these functions: in the objects that the editor has, it names exactly those 21
  imports, three members of `COleDocument` and `COleClientItem`, two of `CByteArray`, and `_getdrive` and `_chdrive`.
  `SECRegistry`, of which the program has nothing but the class record, names 14 of the imports. `SECMultiDocTemplate`,
  of which it has no more, brings the 18 objects of MFC's OLE documents, all of them without a function in the program.
- The same table says which class the toolkit meant where LINK kept one body for several, for the whole body or for one call. The
  class of a call is that of the constructor of the member it is made on.
- Eight functions of the toolkit are equal to functions of MFC and of the runtime, one more is an inline function of MFC, and six are type
  information of MFC's `CObArray`, `CDockState` and `CRectTracker`. The program has the toolkit's copy of each: calls, virtual tables and
  records of the libraries lead into the toolkit's stretch. They are sections of their own in the staged object, so LINK decides
  between them and the libraries' again.

Direct transfers inside a section keep their displacements. Crossings get relative
relocations. The absolute fields come from the census, the exception handlers and
the libraries' data. The editor's compiled objects determine which names must be
defined. The original class records, library sections, Windows imports and source
placements identify external references. The few virtuals LINK folded into another
library refer to that definition by alias. The SDK supplies MFC as usual.

Both staged objects have the mark of the toolkit's compiler. 46 more in `ot701.lib` have nothing else: LINK met 48.

The binary input never enters the repository or the source score. The
[class and slot inventory](../todos/objective-toolkit.md) documents the interface
used by the Windows sources. The portable editor uses its own dialog controls.

## Which of several equal functions LINK kept

LINK makes one function of several only if they agree in the name and the flags of their section, in the rule for duplicates, in the
checksum and in the bytes with what these lead to. At 3,578 places of the program names of the libraries lead to a function, and no two
names of one place differ in the first three. So MFC's `ret` in `.text$AFX_CORE1` stays beside the one in `.text$AFX_CMNCTL`, and the toolkit has two of them for the
libraries: one for functions that may be there once (`__fpclear`), one for those that every object can bring (`~COccManager`).

The first of a sorted list of all functions stays. The sort is not stable, so the choice depends on the whole list, the editor's own
functions included. Where the stock LINK keeps another copy, [fold.tsv](../../config/exact/editor/fold.tsv) has a row for the link with
`--exact`. With these rows every function of the libraries stands at its address.

## What is not known

- The borders of the toolkit's objects.
- Which of the toolkit's headers the original's `stdafx.h` read, and what else 7.01 declared more than 7.0 that no program shows.
- Which file of the editor is the one that left nothing in the program.
