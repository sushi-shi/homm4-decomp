# Flagged levers

A lever is source that steers Visual C++ 6 to an exact match and that nobody would have written so: an invented block or helper
that nothing else shows, a dummy statement. The project accepts a lever only for a function that it makes exactly 100%, and
only after the search for the natural source has ended without a proven answer. Each one carries a comment above the function
that says what it does and what is really known:

    // FLAGGED FOR CLEANUP (accepted for 100%): ...
    VA(0x00401450, 0x20b)
    static std::string insert_commas(int n)

The row begins with the address and the name of the function under the flag, and then its unit: `0x00401450` `insert_commas`.
If the lever makes other functions exact as well, the third column names them with their addresses, and [the scores](../scores.md) count them too.
What has no claim, such as an inline function in a header, has a row with its name alone. The flag of a function that LINK dropped
says `(a placeholder)`, and its row begins with `none in Complete:`.
`homm4 debt` counts the flags as `flagged` and `homm4 debt --sites flagged` lists them; it and `homm4 build --fast` name a flag
without a row and a row without a flag.

Braces round a single statement, a closing `return;` or parentheses are no lever: a developer could have written them. Such a
form has no row here. The comment above the function begins with `// Chosen for the match, not proven: ` and names it, and
`homm4 debt --sites "chosen form"` lists them all.

A lever never replaces a proven name, call, declaration or order, and no other function may fall for it. It is a placeholder:
once the whole executable matches, the work goes on here, and a row goes away when the real source is found.

| Function | Unit | What the lever is | What is known |
| --- | --- | --- | --- |
| `0x0047b720` `t_adventure_ai::do_turn` | `adventure_ai` | what the two blocks under the developers' switch `k_shows_computer_turns` call: `frame->set_team_view(color)`, `m_map.get_map_window()` and `window->set_visible(true)` in front of `start_turn()`, `frame->set_team_view(color)` in front of `progress_bar->close()`. The end of the static mark, `0x0047bd00`, comes with them | proven: a constant that is false, four calls behind the first `m_log.flush()` and one behind the second, their places in the debug build, one new local, and that the original costs 62 to 74 tuples and has 19 lines more there. The four calls of ours stand where 2002 has its first, second, third and fifth, and `color` is what the bytes ask for, although the function takes a team. The fourth call of 2002 has 40 bytes in front, those of a virtual function of `m_map`, of one of Windows or of one with several arguments; it is left out, since no function is known and with it the block is too dear in Complete, whose block probably has less in it. No name of a called function and not that of the switch is proven |
| `0x004c2c40` `t_adventure_frame::net_send_full_update` | `adventure_frame` | a bare block round `int size = m_map_image->size();` and the two lines that write the size and the picture of the map | proven: the size has a scope of its own, since it shares its place in the frame with a value of an earlier statement. Not a helper: the one that would hold the same three steps here and in `restore_map_image` leaves 20 tuples for the constructor of `t_streambuf_write_failure`, which costs 54 and is expanded in both. Without the block the function has all instructions and another place for the size (99.83). A macro with braces fits as well. The debug build has another body here |
| `create_aligned_bonus` | `artifact_effect`, `default_artifacts` | five inline functions of `artifact_props.h` that nobody calls, one behind each of five classes, with `create_movement`, `create_skill`, `create_spell_with_attack` and `create_spell_charges` | they make no function exact, only the order of the two units: 11 of their 392 functions stand elsewhere without them. Proven: something in the header asks for `t_effect` of these five kinds, each behind its base class, in 2002 and in Complete. Not a typedef, not a specialization of the constructors (both compiled). The debug build has no such functions, and `default_artifacts` has functions of its own that make four of the five |
| none in Complete: `t_bink_wrapper::write` | `bink_wrapper` | the whole body: a function that reads the film's file and writes it out. LINK drops it, as it dropped the original | proven: the name and the parameter; 0x257 bytes and 13 calls at 49 90 96 c2 e3 f2 133 195 1b5 1dd 1fa 22e 24d in the debug build; `"rb"` among the data of this source at `0x00a5abe8`; that it names `ftell` and then `fread`, first of all units. `c_str` as the argument of `fopen` fits 90 and 96. The end fits more than 0x80 bytes of locals, one string that is destroyed there and a call through a pointer, which can be `BinkGetSummary` but nothing of KERNEL32. It has no `t_owned_array<char>`: the debug build's first one stands in `compressed_filter`. No form that just reads the file and writes it fits: 39 bytes stand behind `fopen`, where the test and the return take 26 to 38 in steps of 3. Nobody runs it: it puts 123,064 bytes of `.data` at their place, and the objects of the runtime into their order |

## What would decide them

One observation is enough for each. The first three rows need another program or text of the game; the debug build of October 2002, the
releases 1.0 to 3.0 and the Mac version have been asked.

| Function | It becomes a fact, or falls, with |
| --- | --- |
| `0x0047b720` `do_turn`, the block | a program in which the constant is true: it shows the calls. A program whose marks of `do_turn` and `start_turn` lie 52 lines apart has no block |
| `t_bink_wrapper::write`, the body | a text of 13 calls at the distances of the row above, in another program of the company that plays films |
| `0x0089bf40` `t_town::read`, `0x0068f1f0` `update_text_and_creators`, braces round the arms | two line numbers of the original, one in front of the function and one behind it: the braces take two lines for each arm. No release has a mark in these files |
| `0x005f4660` `append_handler`, the closing `return;` | another exact function that has a second destructor at its end which nothing reaches, and no `return;` there: then the `return;` is not needed |
| `0x00577b00` `mark_gate`, the closing `return;` | a proven form elsewhere that costs one tuple more and leaves no code in the debug build, in a line that `mark_gate` has too: the call of `get_open_rect` or of `set_gate`, or the loops. Twelve forms are enough today |
| `0x00709820` `do_apply_lighting`, `break`, `default` and `!= 0` | the same for the shifts and masks: 28 or 29 tuples are missing for the Chinese edition, and seven of fourteen forms fill them |

No include decides one of the six in `adventure_ai`, `town`, `dialog_caravan_creation`, `combat_creature`, `battlefield` and
`draw_adventure_tile`. In each of these units every header of the game that it does not read was added at its alphabetical place, every
include was taken out as far as the source compiles without it, and each two neighbours were exchanged, on the sources without the
levers. Only `network_manager.h` and `network_peer.h` change one of the functions: they take `do_turn` further away, and three exact
functions of its unit fall.

## Includes for the state of the compiler

Each of these lines keeps one function exact: what stands in front of a function moves the state in which the compiler meets it.
They hold only as long as nothing changes in front of them. The lines that only held the order of type information and adjustors, or
the mark of a class with `t_uncopyable` twice among its bases, are gone: the exact link has both in its tables
([what was tried](../todos/last-step.md#tried-in-the-source-and-left-to-the-table)).

| Include | Unit | What it gives | What is known |
| --- | --- | --- | --- |
| `surface_description.h` | `map_renderer` | `t_map_renderer::t_impl::dirty` (`0x0077ed10`) is exact, and the order of the unit stays right | the function fell by one instruction when headers lost names on 26 December; it wants a few names more in front. `script_target_type.h` does the same, and so does either in front of the own header: five forms tried, five right |
| `adv_object_strings.h` | `adv_object_type` | `read` of a `t_qualified_adv_object_type` (`0x00465e50`) is exact, and the order of the unit stays right | the function fell by one instruction when headers lost names on 26 December; it wants a few names more in front. Nine of the ten smallest headers that the unit does not read do it (not `abstract_grail_data_source.h`); 24 forms of the own header's place, of class names and of the order of the includes do not |

## Placeholders of the link

LINK met objects and names in the original that left no code in it, and still they decide bytes: it counts them in the Rich header,
whose checksum decides where the PE header stands, and they move the entries of the import tables. Where no source and no library
shows them, C files of ours or a stand-in names something in their place. If the number or the order of one of them ever contradicts
another section, it goes first. "Chosen" means: met and dropped by the original's LINK; only their number is known, the names are
chosen.

| Where | What | Proven | Not proven |
| --- | --- | --- | --- |
| `gamespy.tsv` | the 47 functions of `gqueryreporting.c`, `md5c.c` and `nonport.c`, which LINK dropped: sections with a length and relocations, without code, in the objects of `gamespy_query.c`, `gamespy_md5.c` and `gamespy_platform.c` | the three files, by their data; the number of the names that LINK met and dropped (13 of WSOCK32, two of KERNEL32), of which these functions give ten and two; `clock`: its object is in the program | the version of the files: later ones have up to 51 functions. LINK's choices fit 47, 81 and 108 functions equally well |
| `gamespy_query.c`, `gamespy_platform.c` | `.bss`: 792 and 260 bytes | 2,876 bytes for all files of the library | the parts: they are those of the same kit |
| `gamespy_rest_1.c` | `strncpy`, `_strdup`, `tolower`, `strchr` | their objects stand in this order in front of `clock`'s in the program | that this file names them |
| the same | `send`, `recv`, `__WSAFDIsSet` | three more names of WSOCK32 | chosen; the published `gserverlist.c` calls all three, but leaves data that the program lacks |
| the same | `strdup`, `qsort` | one alias of `OLDNAMES.LIB` and one object of LIBCMT that left nothing in the program, both only since GameSpy came in | chosen; the published `darray.c` calls `qsort`, but no published set of files fits all of this |
| the same | 1,824 bytes of `.bss` | the rest of the 2,876 | that one file has them |
| `gamespy_rest_2.c` to `gamespy_rest_4.c` | nothing | the Rich header counts nine C objects: two for SmartHeap, three with data, and four more | all else |
| `heap.c`, `pool.c`, `syswin32.c` of SmartHeap | ten of the 44 functions that LINK dropped, as C in [our source](../../vendor/smartheap-6.01/README.md#what-is-dropped), each under a comment that begins with `Dropped:`. The compiler makes their sections, and LINK drops them as it did; nothing is put into an object | that they were there, and where: other versions of the library have them, and the Russian 1.0 has its order only with one of them ([linked-objects.md](../reference/linked-objects.md#smartheaps-objects)); two of them name `HeapReAlloc` and `GetCurrentProcessId`, which the import table and the Rich header show | the bodies: they say what the DLLs of 6.00.3 and 6.01.3 do, and the program has nothing to hold them against. The other 33 dropped functions are named in comments only |
| `shnew.cpp` of SmartHeap | operator delete beside operator new, equal to `free` | the Polish 3.0 kept this copy behind operator new, Complete the other one; LINK folds only what is equal | nothing |
