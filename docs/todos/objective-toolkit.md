# Objective Toolkit: what a reconstruction has to make

The campaign editor is linked with Stingray's Objective Toolkit Pro 7.0 and the Foundation Library that belongs to it
([how that is known](../reference/editor-libraries.md#the-toolkit)). The exact link of the editor needs both byte for byte, and
nothing may come from the program's bytes or from the vendor's source. So they are reconstructed, as SmartHeap was for the game
([vendor/smartheap-6.01](../../vendor/smartheap-6.01/README.md)). This page is the list for whoever does it. Nothing of it is
started: the editor's own code comes first, because it shows how the toolkit is used.

The source goes to `vendor/objective-toolkit/`, where the toolkit's resource scripts already stand.

## What is to be made

| Part | From | Functions | Bytes | How it is compiled |
| --- | --- | ---: | ---: | --- |
| the toolkit | 0x280045 | 1,966 | 227,254 | for size, every function a section of its own, packed: five bytes of padding in all |
| its status bar among MFC's sections | 0x2ceed9, 0x2db7cc | 35 | 2,579 | MFC's section names (`.text$AFX_CORE3`, `.text$AFX_INIT`) |
| the Foundation Library | 0x2bb590 | 17 | 1,746 | for speed, every function on a multiple of 16 |

The compiler is Visual C++ 6.0 with Service Pack 3, build 8447: `msvc6-sp3` in [config/project.toml](../../config/project.toml),
the one that compiles zlib. The Rich header counts 48 C++ objects of that build. MFC is the static one, with type information
and exception handling on. All addresses are RVAs of `campaign_editor.exe`.

Half of the functions are short: the median is 55 bytes, 686 are under 32 bytes, 69 are over 500 and hold a quarter of the code.
1,047 are virtual functions of the toolkit's classes.

## The tables

- [toolkit-classes.tsv](../../config/retail/editor/toolkit-classes.tsv): the 104 classes with size, bases, the length of the
  virtual table, where the class's code stands, its header and the number of its object.
- [toolkit-virtuals.tsv](../../config/retail/editor/toolkit-virtuals.tsv): the 4,308 slots of the virtual tables. 1,815 are
  slots of an MFC class and have MFC's name; 2,481 are the toolkit's own and have none.
- [toolkit-headers.tsv](../../config/retail/editor/toolkit-headers.tsv): the header of 31 classes.
- [library-objects.tsv](../../config/retail/editor/library-objects.tsv) and
  [library-zones.tsv](../../config/retail/editor/library-zones.tsv): what stands around the toolkit.

`homm4 --image editor library-objects --classes` writes the first two.

## What a name rests on

| Kind of name | Where it comes from | How sure |
| --- | --- | --- |
| classes, namespaces, bases | the program's type information | certain |
| the size of an object | MFC's record of `DECLARE_DYNAMIC` in the program, for 55 classes | certain |
| a virtual function that an MFC class declares | MFC's own table in `NAFXCW.LIB`, by slot | certain |
| a message handler's message | the class's message map in the program | certain; the handler's name is ours |
| keys, window messages, class names of windows | the texts that the code names: `ToolBarInfoEx`, `WM_SECTOOLBARWNDNOTIFY`, `Stingray::WM_SYSCOMMANDEX` | certain |
| identifiers of resources | the numbers in the program's resources: dialogs from 20500, texts from 20526 and 43004 | the numbers certain, their names ours |
| the header of a class, public members, which of them are virtual | the vendor's published class reference of a later version | likely: mark it so wherever it is used |
| everything else | ours | says so |

Released DLLs of the toolkit, which other programs shipped, export their functions by number. They give the classes, sizes and
virtual tables of 6.02, 6.03, 7.1, 7.11 and 8.01, which fixed the version, and no name of a member. A slot of the toolkit's own
has therefore no proven name anywhere.

## The classes in the order of the code

A row is what is known to be one object of the library: classes whose code overlaps, a class inside another, and classes of one
header. The code is packed, so no padding shows a border, and two rows that follow each other can be one object: there are 57
rows, and the Rich header counts 48 objects, the Foundation Library's among them. `From` is the first function that a class of the row alone wrote; the functions and bytes run to
the next row, so the constructors and helpers in front of a class's first virtual function are counted to the row before.
`Called` is how many of the functions the editor's own code calls directly.

| Row | From | Functions | Bytes | Virtual | Called | Header (likely) | Classes | Bases of the editor's classes |
| ---: | --- | ---: | ---: | ---: | ---: | --- | --- | --- |
| 1 | 0x280045 | 107 | 8,480 | 41 | 8 | `olbar.h` | `SECShortcutBar` | `t_adv_object_palette_group_window` |
| 2 | 0x282165 | 26 | 3,070 | 10 |  | `secbar.h` | `SECBar` |  |
| 3 | 0x282d63 | 7 | 1,248 | 1 |  |  | `SECListBoxDragWnd` |  |
| 4 | 0x283243 | 7 | 509 | 2 |  |  | `SECFakeButton` |  |
| 5 | 0x283440 | 8 | 1,218 | 2 |  |  | `SECListBoxEdit` |  |
| 6 | 0x283902 | 14 | 1,144 | 3 | 3 |  | `SECListBoxEditorHelper` |  |
| 7 | 0x283d7a | 48 | 7,056 | 31 | 6 | `lstbxedt.h` | `SECListBoxEditor` | `t_adv_object_palette_group_listbox` `t_adv_object_palette_listbox` |
| 8 | 0x28590a | 52 | 6,635 | 26 | 5 | `secwb.h` | `SECWorksheet` `SECWorkbookClient` `SECWorkbook` | `t_main_frame` `t_child_frame` |
| 9 | 0x2872f5 | 21 | 2,162 | 10 |  |  | `SECControlBarWorksheet` |  |
| 10 | 0x287b67 | 95 | 14,958 | 49 | 8 | `swinmdi.h` | `SECMDIFrameWnd` `SECMDIChildWnd` |  |
| 11 | 0x28b5d5 | 11 | 669 | 3 |  |  | `SECControlBarMDIChildWnd` |  |
| | 0x28b872 | 21 | 960 | 8 | 2 | | `SECMsgFilter::Descriptor` and its table, MFC collection templates | |
| 12 | 0x28bc32 | 72 | 16,859 | 34 | 8 | `sbardock.h` | `Splitter` `SECDockBar` `ClientEdge` | `t_dock_bar` |
| 13 | 0x28fe0d | 36 | 5,020 | 13 | 5 |  | `SECMiniDockFrameWnd` | `t_mini_dock_frame_window` |
| 14 | 0x2911a9 | 29 | 4,516 | 20 | 1 | `sbarcore.h` | `SECControlBar` | `t_docking_frame` `t_fixed_size_control_bar` |
| 15 | 0x29234d | 9 | 774 | 5 |  |  | `SECCustomToolCmdUI` |  |
| 16 | 0x292653 | 96 | 14,385 | 49 | 1 | `tbarcust.h` | `SECCustomToolBar` |  |
| 17 | 0x295e84 | 25 | 2,133 | 13 | 1 |  | `SECCustomToolBarInfoEx` |  |
| 18 | 0x2966d9 | 21 | 5,909 | 8 | 6 |  | `SECDockContext` | `t_dock_context` |
| 19 | 0x297dee | 48 | 7,327 | 21 |  | `swinfrm.h` | `SECFrameWnd` |  |
| 20 | 0x299a8d | 10 | 347 | 3 |  |  | `SECComboBtn` |  |
| 21 | 0x299be8 | 26 | 2,050 | 7 |  |  | `SECComboBtnEdit` |  |
| 22 | 0x29a3ea | 66 | 5,153 | 39 | 1 | `tmenufrm.h` | `SECMenuBar` `SECBtnCaption` `SECCapMenuBtn` `SECMDIMenuBar` |  |
| 23 | 0x29b80b | 25 | 2,653 | 21 |  |  | `SECMenuBarMessages` |  |
| 24 | 0x29c268 | 37 | 1,684 | 7 | 6 |  | `SECMenuBarFeature` |  |
| 25 | 0x29c8fc | 39 | 4,044 | 16 |  | `tbarmgr.h` | `SECToolBarManager` |  |
| 26 | 0x29d8c8 | 86 | 7,748 | 25 | 8 | `tbarpage.h` | `SECCustomizeToolBar` `SECToolBarCmdPage` `SECTBBtnGroup` `SECMenuBtnGroup` `SECMenuListBox` `SECToolBarSheet` |  |
| 27 | 0x29f70c | 21 | 698 | 10 |  | `tbarsdlg.h` | `SECToolBarsPage` |  |
| 28 | 0x29f9c6 | 13 | 535 | 5 |  |  | `SECNewToolBar` |  |
| 29 | 0x29fbdd | 77 | 7,848 | 41 |  |  | `SECShortcutListCtrl` `ListDropTarget` `ScrollButton` |  |
| 30 | 0x2a1a85 | 21 | 524 | 6 |  |  | `SECIcon` |  |
| 31 | 0x2a1c91 | 11 | 1,708 | 7 |  |  | `ScxButtonMsgFilter` |  |
| 32 | 0x2a233d | 10 | 517 | 6 |  |  | `ScxButtonMDIMaxChildMsgFilter` |  |
| 33 | 0x2a2542 | 8 | 246 | 4 |  |  | `ScxButtonMDIChildMsgFilter` |  |
| 34 | 0x2a2638 | 7 | 267 | 3 |  |  | `ScxCaptionNCRDBLClkFilter` |  |
| 35 | 0x2a2743 | 7 | 385 | 3 |  |  | `ScxNCRDBLClkMDIMaxChildMsgFilter` |  |
| 36 | 0x2a28c4 | 7 | 319 | 3 |  |  | `ScxContextMenuFilter` |  |
| 37 | 0x2a2a03 | 55 | 5,560 | 41 |  |  | `ScxMsgFilter` |  |
| 39 | 0x2a3fbb | 10 | 1,085 | 6 |  |  | `SECCaptionMsgFilter` |  |
| 40 | 0x2a43f8 | 8 | 572 | 4 |  |  | `SECCaptionControlListMsgFilter` |  |
| 41 | 0x2a4634 | 8 | 421 | 4 |  |  | `SECCapConLstMDIMaxChildMsgFilter` |  |
| 42 | 0x2a47d9 | 4 | 125 | 1 |  |  | `SECCaptionControlMsgFilterTimer` |  |
| 43 | 0x2a4856 | 40 | 3,262 | 23 |  |  | `SECCaptionControlMsgFilter` `SECNcMsgFilter` |  |
| 44 | 0x2a5514 | 9 | 1,576 | 3 |  |  | `SECBmpMgr` |  |
| 45 | 0x2a5b3c | 22 | 1,438 | 14 |  |  | `SECDocTemplateUtils` |  |
| 46 | 0x2a60da | 19 | 4,485 | 14 |  |  | `SECDockState` |  |
| 47 | 0x2a725f | 21 | 6,995 | 15 |  |  | `SECControlBarInfo` |  |
| 48 | 0x2a8db2 | 94 | 9,311 | 19 |  |  | `SECBmpMenuPlugIn` |  |
| 49 | 0x2ab211 | 27 | 3,298 | 24 |  | `tbtnstd.h` | `SECStdBtn` |  |
| 50 | 0x2abef3 | 14 | 1,390 | 3 |  |  | `SECToolBarRectTracker` |  |
| 51 | 0x2ac461 | 31 | 3,855 | 18 |  | `perstree.h` | `SECPersistentTreeNode` `SECPersTreeNodeKeyValuePair` |  |
| 52 | 0x2ad370 | 24 | 1,948 | 16 |  |  | `SECWndBtn` |  |
| 53 | 0x2adb0c | 27 | 2,126 | 13 |  |  | `SECTBMenuBtn` |  |
| 54 | 0x2ae35a | 279 | 33,948 | 220 | 1 | `slstctl.h` | `SECListBaseC` `SECListCtrl` |  |
| 55 | 0x2b67f6 | 34 | 2,398 | 16 |  |  | `SECDockableFrame` |  |
| 56 | 0x2b7154 | 7 | 236 | 3 |  |  | `SECListEdit` |  |
| 57 | 0x2b7240 | 9 | 1,467 | 3 |  |  | `SECListTip` |  |

The last rows of the code, behind `SECListTip`, run to 0x2b77fb; there `CTL3D32S.LIB` begins.

Classes with a record of `DECLARE_DYNAMIC` and no virtual table of their own in the program, so only their record was kept:
`SECToolBar` (356 bytes), `SECReBar` (120), `SECRegistry` (80), `SECMultiDocTemplate` (176).

## What the editor uses

- **Nine classes derive from six of the toolkit's**: `t_main_frame` from `SECWorkbook`, `t_child_frame` from `SECWorksheet`,
  `t_docking_frame` and `t_fixed_size_control_bar` from `SECControlBar`, `t_dock_bar` from `SECDockBar`,
  `t_mini_dock_frame_window` from `SECMiniDockFrameWnd`, `t_dock_context` from `SECDockContext`,
  `t_adv_object_palette_group_window` from `SECShortcutBar`, and the two palette list boxes from `SECListBoxEditor`.
- **70 functions are called directly**, at 123 places: the column `Called` above. They give parameters and return types first.
- Everything else is reached through virtual tables, message maps and the toolkit's own calls: toolbars, the menu bar, the
  status bar, the caption buttons and the dialogs to customize them.

So the order of work follows the editor: rows 1, 7, 8, 12, 13, 14 and 18 with the base of the workbook (row 10), then the toolbars and menus
(15 to 17, 20 to 28, 49 to 53), the message filters (31 to 43), and the list control last (row 54, a seventh of all code,
used through the shortcut bar).

## What comes for nearly nothing

- **The status bar.** `SECStatusBar` and `SECStatusCmdUI` are MFC's own source file of the status bar, compiled for a base class
  `SECControlBar`: 25 of the 35 functions have the very bytes of `barstat.obj` in `NAFXCW.LIB`, the other 10 differ where they
  call the base class. MFC's source is part of Visual C++.
- **Pieces of MFC's toolbar and views** inside the toolkit's stretch, with MFC's bytes and section names: five functions of
  `bartool.obj`, one each of `viewform.obj` and `winsplit.obj`. The toolkit's classes take these from MFC's source in the same way.
- **MFC's collection templates**: `CArray`, `CMap`, `CList` and the typed pointer lists for the toolkit's types, 19 functions
  that only such tables hold. They come from MFC's headers.
- **What the macros write**: `CreateObject` and `GetRuntimeClass` for the 55 classes with a record, `GetMessageMap` for the 32 with
  a message map, and the destructor that deletes for every class with a table.
- **The resources**: the toolkit's dialogs, menus, toolbars and texts are already rebuilt as resource scripts in
  `vendor/objective-toolkit/resources/`.

## What is open

- 7.0 or 7.01: a released DLL of 7.0.000 agrees in every class size. No DLL of 7.01 was found.
- The borders of the 48 objects, and which of them are the Foundation Library's.
- The names of the toolkit's own 2,481 slots, of its non-virtual functions and of all its variables.
- The compiler's options beyond what the code shows, and the version of MFC's headers that the library was built with.
