# Campaign editor levers

See [match-only forms](editor.md#match-only-forms) for the alternatives tried and [the game table](levers.md) for the format.

| Function | Unit | What the lever is | What is known |
| --- | --- | --- | --- |

## Modelled inputs of the link

These are no source. [levers.md](levers.md) has the two others of the editor, `untraced_object.cpp` and the empty objects of `toolkit.lib`.

| Where | What | Proven | Not proven |
| --- | --- | --- | --- |
| [toolkit-requests.tsv](../../config/retail/editor/toolkit-requests.tsv), kinds `inline` (one row) and `equal` (eight) (`apart` and `twin` in `build/stingray.py`) | nine short functions of the Toolkit, such as 0x297ded with nothing but `ret`, are sections of their own in the staged object, so that LINK can merge a library's equal function with them. Each has the length, the checksum and the rule for duplicates of that function | each address: a call or a virtual table of MFC or of the runtime leads there, into the Toolkit's code. The checksum: it is the CRC-32 of the bytes. The rule for duplicates and the name of the section: names of the libraries lead to 3,578 places of the original, and no two names of one place differ in them | the names that the Toolkit gave these functions, and that no more of its functions were merged with its own: that leaves no trace |
| the same table, kind `type` (six) | the type descriptors and base class records of `CObArray`, `CDockState` and `CRectTracker` are sections of their own in the staged Toolkit, too | MFC's own records of these classes lead into the Toolkit's stretch: LINK met its copies first | nothing |
| [toolkit-sections.tsv](../../config/retail/editor/toolkit-sections.tsv), the end of `.bss` | the last four bytes (0x45a658) | the variables of `CTL3D32S.LIB` stand behind them, and these need no filler | that they are the Toolkit's: nothing refers to them |
| [htmlhelp.cpp](../../vendor/htmlhelp/htmlhelp.cpp) | `HtmlHelpW`, which LINK drops, with three variables of its own, and the names `control`, `tried` and `html_help` | the variables of `HtmlHelpA` stand 8 bytes apart in 24 bytes, so three more of 4 bytes stand between them. Microsoft's library exports `HtmlHelpW` | that the three are those of `HtmlHelpW`. The names are ours: the compiler orders the six by a hash of them |
| [heap.c](../../vendor/smartheap-6.01/heap.c) | `shi_heapUnused` is left out for the editor (`SHI_MFC`) | the editor has no such variable, the DLL of 6.01.3 neither, and the game has | why: whether another build of the library or another object of it |
