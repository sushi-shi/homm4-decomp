# Flagged levers

A lever is source that steers Visual C++ 6 to an exact match and that nobody would have written so: an invented block or helper
that nothing else shows, a dummy statement. Braces round a single statement, a closing `return;` or parentheses are none: a
developer could have written them, and the note at the function says that the form is chosen and not proven. The project accepts a lever only for a function that it makes
exactly 100%, and only after the search for the natural source has ended without a proven answer. Each one carries a comment
above the function that says what it does and what is really known:

    // FLAGGED FOR CLEANUP (accepted for 100%): ...

A lever never replaces a proven name, call, declaration or order, and no other function may fall for it. It is a placeholder:
once the whole executable matches, the work goes on here, and a row goes away when the real source is found.

| Function | Unit | What the lever is | What is known |
| --- | --- | --- | --- |
| `0x0089bf40` `t_town::read` | `town` | braces round the fifteen single statements that are arms of an `if` with `else`: 30 tuples | the original costs 29 to 34 tuples more than without them, in the first release (1.0) too. The debug build has our calls and distances, so what is missing leaves no trace there either. `erase` of the prisoners, `0x008a17e0`, comes with it |
| `0x00577b00` `t_battlefield::mark_gate` | `battlefield` | the braces of the inner loop: 2 tuples. `open_gate` `0x00577ba0` and `check_gate_close` `0x00577c30` are exact by it | both callers call it in every release and in the debug build, so it costs 175 or more; the text without the braces costs 174. Twelve forms are enough, and nothing tells them apart. No function that it calls can be the reason: its cost counts its own text only, and the debug map proves the names, results and parameters of all ten. The braces are no habit: `gate_is_blocked` has them round an `if` and is exact without them, and `initialize` `0x00561150` falls to 95.90 with them round the one simple statement of a loop |
| `0x005f4660` `t_combat_creature::append_handler` | `combat_creature` | the closing `return;` | at the end of the original stands a second destructor of the parameter `handler` that nothing reaches, in version 1.0 too, as if the function had a second exit. No function copied into it can be the reason: the exact functions leave none of their costs the room that is needed. It is no habit: 50 exact functions would change their calls with a closing `return;` |
| `0x0068f1f0` `t_dialog_caravan_creation::update_text_and_creators` | `dialog_caravan_creation` | braces round the twelve single statements that set the text of a purchase: 24 tuples | the original costs 17 to 57 tuples more than without them, and the first release bears up to 47. Without `can_act()` the text is equal to the debug build in every byte |
| `0x0047b720` `t_adventure_ai::do_turn` | `adventure_ai` | a block under `if (false)` in front of `start_turn()`, with five calls that only have the right cost: about 67 tuples. The end of the static mark, `0x0047bd00`, comes with it | the original costs 62 to 74 tuples and has 19 lines more there. The debug build has four calls more behind the first `m_log.flush()` and one behind the second. None of them has a name |
| none in Complete: `t_bink_wrapper::write` | `bink_wrapper` | the whole body: a function that reads the film's file and writes it out. LINK drops it, as it dropped the original | proven: the name and the parameter; 0x257 bytes and 13 calls at 49 90 96 c2 e3 f2 133 195 1b5 1dd 1fa 22e 24d in the debug build; `"rb"` among the data of this source at `0x00a5abe8`; that it names `ftell` and then `fread`, first of all units. `c_str` as the argument of `fopen` fits 90 and 96. The end fits more than 0x80 bytes of locals, one string that is destroyed there and a call through a pointer, which can be `BinkGetSummary` but nothing of KERNEL32. It has no `t_owned_array<char>`: the debug build's first one stands in `compressed_filter`. No form that just reads the file and writes it fits: 39 bytes stand behind `fopen`, where the test and the return take 26 to 38 in steps of 3. Nobody runs it: it puts 123,064 bytes of `.data` at their place, and the objects of the runtime into their order |
| `0x006e48e0` `t_network_setup::process_message` | `dialog_network_setup` | two inline functions of ours, `add_player` (37) and `set_alignment` (72), beside ordinary forms (24 to 28) | at the difficulty 132 to 176 of the budget are gone that a text without them has left. No helper that other units share can cost more, and with dead statements in their place all bytes are equal, too. No version and not the Mac shows what it is |

## Placeholders of the link

LINK met objects and names in the original that left no code in it, and still they decide bytes: it counts them in the Rich header,
whose checksum decides where the PE header stands, and they move the entries of the import tables. Where no source and no library
shows them, C files of ours or a stand-in names something in their place. If the number or the order of one of them ever contradicts
another section, it goes first. "Chosen" means: met and dropped by the original's LINK; only their number is known, the names are
chosen.

| Where | What | Proven | Not proven |
| --- | --- | --- | --- |
| `gamespy_query.c`, `gamespy_platform.c` | what they call: `ntohs`, `bind`, `htonl`, `recvfrom`, `select`, `sendto`; `WSAStartup`, `WSACleanup`, `ioctlsocket`, `setsockopt`, `GetTickCount`, `QueryPerformanceCounter`, `clock` | 13 names of WSOCK32 and two of KERNEL32 were dropped, behind the last C++ object. `clock`: its object is in the program | the names of Windows. GameSpy's published kit of about that time, compiled with our compiler, names these, and its initialized data has the size of the game's |
| the same | `.bss`: 792 and 260 bytes | 2,876 bytes for all files of the library | the parts: they are those of the same kit |
| `gamespy_rest_1.c` | `strncpy`, `_strdup`, `tolower`, `strchr` | their objects stand in this order in front of `clock`'s in the program | that this file names them |
| the same | `send`, `recv`, `WSAGetLastError` | three more names of WSOCK32 | chosen |
| the same | `strlwr` | one alias of `OLDNAMES.LIB` and one object of LIBCMT that left nothing in the program, both only since GameSpy came in | chosen |
| the same | 1,820 bytes of `.bss` | the rest of the 2,876 | that one file has them |
| `gamespy_rest_2.c` to `gamespy_rest_4.c` | nothing | the Rich header counts nine C objects: two for SmartHeap, three with data, and four more | all else |
| `stand-ins.tsv` | SmartHeap's stand-in as 18 objects | the number, by the Rich header, and that LINK takes these 18 in the order of the program ([linked-objects.md](../reference/linked-objects.md#smartheaps-objects)) | where one ends: the cuts are chosen |
| `FOLDED` in `vendor.py` | operator delete is an alias of `free` in the object of operator new | they are one function in the program, and the map of 2002 has operator delete beside operator new | that it was an equal function, which LINK folded |
| `DROPPED` in `vendor.py` | `HeapReAlloc`, `HeapSize`, named by the stand-in for SmartHeap | two names of KERNEL32 stood in front of `FindClose`, brought by a library. `HeapReAlloc` is one, since the runtime names it only later | `HeapSize` is chosen |
