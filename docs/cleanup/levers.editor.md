# Campaign editor levers

See [match-only forms](editor.md#match-only-forms) for the alternatives tried and [the game table](levers.md) for the format.

| Function | Unit | What the lever is | What is known |
| --- | --- | --- | --- |

## Modelled inputs of the link

These are no source. [levers.md](levers.md) has the two others of the editor, `untraced_object.cpp` and the empty objects of `toolkit.lib`.

| Where | What | Proven | Not proven |
| --- | --- | --- | --- |
| [toolkit-requests.tsv](../../config/retail/editor/toolkit-requests.tsv), kinds `inline` (one row) and `equal` (eight) (`apart` and `twin` in `build/stingray.py`) | nine short functions of the Toolkit, such as 0x297ded with nothing but `ret`, are sections of their own in the staged object, so that LINK can merge a library's equal function with them. Each has the length, the checksum and the rule for duplicates of that function | each address: a call or a virtual table of MFC or of the runtime leads there, into the Toolkit's code. The checksum: it is the CRC-32 of the bytes. The rule for duplicates and the name of the section: at 3,577 places of the original where names of the libraries lead, no two differ in them | the names that the Toolkit gave these functions, and that no more of its functions were merged with its own: that leaves no trace |
