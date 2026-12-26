# Flagged levers

A lever is source that steers Visual C++ 6 to an exact match and that nobody would have written so: an invented block or helper
that nothing else shows, a dummy statement. The project accepts a lever only for a function that it makes exactly 100%, and
only after the search for the natural source has ended without a proven answer. Each one carries a comment above the function
that says what it does and what is really known:

    // FLAGGED FOR CLEANUP (accepted for 100%): ...
    VA(0x00401450, 0x20b)
    static std::string insert_commas(int n)

The row begins with the address and the name of the function under the flag, and then its unit: `0x00401450` `insert_commas`.
If the lever makes other functions exact as well, the third column names them with their addresses, and README counts them too.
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
| `0x0047b720` `t_adventure_ai::do_turn` | `adventure_ai` | four calls under `if (false)` in front of `start_turn()` and one in front of `progress_bar->close()`, which only have the right cost and the right places. The end of the static mark, `0x0047bd00`, comes with them | the original costs 62 to 74 tuples and has 19 lines more there. The debug build has four calls more behind the first `m_log.flush()` and one behind the second, and one new local at least. What stands in front of each call fits, in order: a constant that is false and `near->f(local)`; `m_map.f()`; `x.f(constant)`; a virtual function of `m_map` or one of Windows; the same as the first. No name is known. Of 1,794 forms measured, the cheapest set with all of this costs 72 to 74 tuples, with a virtual function of `m_map` 77 or more: Complete's block probably has less in it than the debug build's |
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

Of the classes that have `t_uncopyable` twice among their bases, the compiler calls one ambiguous in its type information: the one
whose record has the lowest place in its memory, counted within 16 KB. It is one byte in `??_R3`. The place depends on every name in
front, so each other header moves it, and these lines hold only as long as nothing changes in front of them. A change of a header
that these units read can make one of them needless or insufficient; `homm4 order --states UNIT` tells.

"Chance" says how often a random change in front gives the original's mark: where it is high, the lever says next to nothing about the
source of 2002. No line changes the code of a function or brings an initializer.

| Include | Unit | What it gives | What is known |
| --- | --- | --- | --- |
| `artifact_spell_icon.h` | `basic_dialog` | the mark is on `t_abstract_resource_cache_data<t_dialog_box_bitmaps>` | the mark is right in a narrow range of states only: with 12 to 108 plain names more in front it is wrong with this line, and so it was with `bitmap_layer_cache.h`, which stood here until a member of `basic_dialog.h` got another type (26 December). Of 40 small headers that the unit does not read, 10 give the mark at their place in the alphabet. The original names `t_dialog_box_cache` or its base earlier than ours; the header that does it is not known: the unit's own `dialog_box_cache.h` gives the mark at five other places of the list, and as an include of `dialog_box.h` it does not |
| `copy_on_write_ptr.h` | `combat_object_model_cache` | the mark is on `t_abstract_resource_cache_data<t_compound_object_model>` | chance 55% |
| `animation_cache.h` | `scrollbar` | no class of the unit has the mark | the original read one more header with a cache in this unit (four of seven editions have no mark on its classes), and which one is not known. Of 24 headers with a cache, this one and `scaled_animation_cache.h` give the mark; it holds in 11 of 15 shifts of the compiler's memory (`button_cache.h`, which stood here as the chosen one together with a flagged `abstract_bitmap.h`: 7 of 15). The source uses neither. It brings 2 of the 4 numbers of the initializers that the unit lacks against the debug build |
| `abbreviate_number.h` | `combat_actor_model_cache` | the order of type information and adjustors, and the marks | one state of the compiler's memory; found by trying the small headers that the unit does not read |
| `abstract_file.h` | `chain_lightning` | the order of type information and adjustors, and the marks | one state of the compiler's memory; found by trying the small headers that the unit does not read |
| `abstract_adv_object_visitor.h` | `dialog_marketplace` | the order of type information and adjustors, and the marks | one state of the compiler's memory; found by trying the small headers that the unit does not read |
| `adv_actor_action.h` | `campaign_position_choice_dialog` | the order of type information and adjustors, and the marks | one state of the compiler's memory; found by trying the small headers that the unit does not read |
| `diff.h` | `adv_object_strings` | the order of type information and adjustors, and the marks | one state of the compiler's memory; found by trying the small headers that the unit does not read |
| `artifact_spell_icon.h` | `dialog_caravan_view` | the order of type information and adjustors, and the marks | one state of the compiler's memory; found by trying the small headers that the unit does not read |
| `abstract_grail_data_source.h` | `heroes4` | the order of type information and adjustors, and the marks | one state of the compiler's memory; found by trying the small headers that the unit does not read |
| `t_bitmap_group_base` | `actor_sequence_cache` | the order of type information and adjustors | one state of the compiler's memory, calculated by `homm4 order --states`: 8: class t_bitmap_group_base; |
| `t_combat_action_message_displayer` | `cloud_animation` | the order of type information and adjustors | one state of the compiler's memory, calculated by `homm4 order --states`: 3: class t_combat_action_message_displayer; |
| `t_script_context_global` | `combat_window` | the order of type information and adjustors | one state of the compiler's memory, calculated by `homm4 order --states`: 6: struct t_script_context_global; |
| `t_paletted_16_layer` | `compound_object_model` | the order of type information and adjustors | one state of the compiler's memory, calculated by `homm4 order --states`: 2: class t_paletted_16_layer; |
| `t_creature` | `creature` | the order of type information and adjustors | one state of the compiler's memory, calculated by `homm4 order --states`: 3: class t_creature; |
| `t_bitmap_group` | `dialog_blacksmith` | the order of type information and adjustors | one state of the compiler's memory, calculated by `homm4 order --states`: 3: class t_bitmap_group; |
| `t_guild_spell` | `dialog_caravan_creation` | the order of type information and adjustors | one state of the compiler's memory, calculated by `homm4 order --states`: 12: struct t_guild_spell; |
| `t_shared_ptr_base` | `dialog_coliseum` | the order of type information and adjustors | one state of the compiler's memory, calculated by `homm4 order --states`: 3: class t_shared_ptr_base; |
| `t_adventure_object_memory_cache` | `dialog_school_of_magic` | the order of type information and adjustors | one state of the compiler's memory, calculated by `homm4 order --states`: 3: class t_adventure_object_memory_cache; |
| `t_adventure_tile_vertex` | `dialog_view_world` | the order of type information and adjustors | one state of the compiler's memory, calculated by `homm4 order --states`: 7: class t_adventure_tile_vertex; |
| `t_timed_bonus` | `mage_guild_window` | the order of type information and adjustors | one state of the compiler's memory, calculated by `homm4 order --states`: 3: struct t_timed_bonus; |
| `foreign_creature_array_window_controls.h` | `adv_actor_model_cache` | the order of type information and adjustors, and the marks | one state of the compiler's memory; found by trying the small headers that the unit does not read |
| `q_1_name` | `adv_artifact_pile` | the order of type information and adjustors | one state of the compiler's memory, calculated by `homm4 order --states`: so many plain names in front of line 3 |
| `q_1_name` | `army_dialog_base` | the order of type information and adjustors | one state of the compiler's memory, calculated by `homm4 order --states`: so many plain names in front of line 2 |
| `q_1_name` | `chat_window` | the order of type information and adjustors | one state of the compiler's memory, calculated by `homm4 order --states`: so many plain names in front of line 5 |
| `q_1_name` | `combat_spell` | the order of type information and adjustors | one state of the compiler's memory, calculated by `homm4 order --states`: so many plain names in front of line 19 |
| `q_1_name` | `dialog_garrison` | the order of type information and adjustors | one state of the compiler's memory, calculated by `homm4 order --states`: so many plain names in front of line 13 |
| `q_2_name` | `hire_hero_dialog` | the order of type information and adjustors | one state of the compiler's memory, calculated by `homm4 order --states`: so many plain names in front of line 23 |
| `q_1_name` | `hire_hero_dialog` | the order of type information and adjustors | one state of the compiler's memory, calculated by `homm4 order --states`: so many plain names in front of line 17 |
| `t_adv_travelers_backpack` | `adv_mages_chest` | the order of type information and adjustors | the classes of the unit's own header named in front of it, in the original's order: their records lie in this order then, whatever the header takes between them |
| `t_bitmap_layer` | `actor_sequence` | the order of type information and adjustors | the classes of the unit's own header named in front of it, in the original's order: their records lie in this order then, whatever the header takes between them |
| `t_adventure_spell_effect` | `adventure_spell_effect` | the adjustors of its four classes stand in the original's order: 25 of the 26 sections that stood elsewhere | calculated by `homm4 order --states`. The one that is left is the adjustor of `get_subimage_rect(int)`, which has the bytes of that of `get_rect(unsigned long)`: the choice among equal functions |
| `flag_guard.h` | `combat_creature` | the order of type information and adjustors, and the marks | one state of the compiler's memory; found by trying the small headers that the unit does not read |
| `t_mirror_spell_handler` | `magic_mirror` | the order of type information and adjustors | the classes of the unit's own header named in front of it, in the original's order: their records lie in this order then, whatever the header takes between them |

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
| the same | 1,820 bytes of `.bss` | the rest of the 2,876 | that one file has them |
| `gamespy_rest_2.c` to `gamespy_rest_4.c` | nothing | the Rich header counts nine C objects: two for SmartHeap, three with data, and four more | all else |
| `smartheap.tsv` | 44 functions of SmartHeap that LINK dropped: sections with a length and relocations, without code | that they were there: other versions of the library have them, the Polish 3.0 kept one, and the Russian 1.0 has its order only with another ([linked-objects.md](../reference/linked-objects.md#smartheaps-objects)) | five lengths, marked in the table; the other 38 are those of two builds of version 6.0 |
| `FOLDED` in `vendor.py` | operator delete in the object of operator new is a copy of `free` | the Polish 3.0 kept this copy behind operator new, Complete the other one; LINK folds only what is equal | nothing |
