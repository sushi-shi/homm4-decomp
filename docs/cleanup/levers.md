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
| `keep_allowed` | `adv_blacksmith` | an inline function that nobody calls and that names `operator&=` of a set of spells. With it `bitset<188>::set(unsigned int, bool)` (`0x004381e0`) stands behind `operator&=` (`0x004381b0`) as in the original | in the original something that is no template names `&=` in this unit, or nothing names `set` with a number: `hero.h` and `create_items_list` (`0x00437830`) do. 2002 proves the form in `hero.h`; in `create_items_list` `[spell] = true` and seven forms of the two `&` give other code |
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
| `external_resource.h` | `adv_actor_model_cache` | the mark is on `t_abstract_resource_cache_data<t_adv_actor_model_definition>` | chance 2% |
| `artifact_spell_icon.h` | `basic_dialog` | the mark is on `t_abstract_resource_cache_data<t_dialog_box_bitmaps>` | the mark is right in a narrow range of states only: with 12 to 108 plain names more in front it is wrong with this line, and so it was with `bitmap_layer_cache.h`, which stood here until a member of `basic_dialog.h` got another type (26 December). Of 40 small headers that the unit does not read, 10 give the mark at their place in the alphabet. The original names `t_dialog_box_cache` or its base earlier than ours; the header that does it is not known: the unit's own `dialog_box_cache.h` gives the mark at five other places of the list, and as an include of `dialog_box.h` it does not |
| `class t_dialog_box_cache;` | `basic_dialog` | in front of `artifact_icon.h`, with the include above: the type information and the adjustors of the unit in the order of the original (8 sections stood elsewhere on the frozen headers of 26 December) | calculated by `homm4 order --states`; without the include above only 15 plain names do it. The original names this class or its base earlier than our headers do ([the last step](../todos/last-step.md)) |
| `t_named_class_1` | `town_window` | a row of ten typedefs and two forward declarations behind the includes: each class whose adjustor the original has in a known place is named once, in that order (6 adjustors stood elsewhere) | the classes are made together by the bodies of templates at the end of the file, where no declaration can stand between them; `homm4 order --states` finds no smaller state. It says what to look for: something in the original that names these classes in this order |
| `class t_bitmap_group;` | `town_window` | in front of `town_window.h`: with the row above the three conditions that the row leaves | calculated; a plain name or one of three other classes there, or in front of `<assert.h>`, would do the same |
| `class t_function_handler;` | `adventure_frame` | a row of 36 typedefs in front of `army.h`, with four forward declarations, two plain names and `class t_bitmap_group_cache_data;` in front: each class whose type information or adjustor the original has in a known place is named once, in the order of the original (67 sections stood elsewhere). `t_adventure_frame::dig` is exact with it, too | calculated from what the compiler takes of its memory, then compiled; `homm4 order --states` finds no smaller state for the 50 conditions. The classes are made by the bodies of templates at the end of the file, in the order of their first use; the original has them in another order, so something there names them earlier. With one name in place of the two plain ones, or without the forward declaration of the cache data, 34 sections are wrong |
| `t_named_class_37` | `adventure_frame` | the rest of the row, seven typedefs in front of `army_mover.h`: the base classes that must lie above the others | directly behind the row they lie below it |
| `class t_button_cache;` | `adventure_frame` | in front of `adventure_frame.h`: the type information of `t_button_cache` below that of its base, and the place of `t_adventure_frame` among the classes of the row | calculated: of 222 classes that could stand there, alone or in pairs, this one fits the row |
| `memory_buffer.h` | `bitmap_group_cache` | the mark is on `t_bitmap_group_cache_data` | chance 60% |
| `copy_on_write_ptr.h` | `combat_object_model_cache` | the mark is on `t_abstract_resource_cache_data<t_compound_object_model>` | chance 55% |
| `animation_cache.h` | `scrollbar` | no class of the unit has the mark | the original read one more header with a cache in this unit (four of seven editions have no mark on its classes), and which one is not known. Of 24 headers with a cache, this one and `scaled_animation_cache.h` give the mark; it holds in 11 of 15 shifts of the compiler's memory (`button_cache.h`, which stood here as the chosen one together with a flagged `abstract_bitmap.h`: 7 of 15). The source uses neither. It brings 2 of the 4 numbers of the initializers that the unit lacks against the debug build |
| `t_expression_context_town` | `adventure_ai` | with `random_monster_experience.h` and `spell_set.h` further down: type information and adjustors stand in the original's order, and with them the 16 bytes of the adjustor of `get_creature_array` | the class named in front of `adventure_ai.h` puts right what that header makes, and so does nearly every other name there; the two headers put right `t_abstract_function_1` below `t_bound_handler_1`, which 2 of 5,821 calculated pairs do |
| `menu_commands.h` | `quest_site` | the adjustors stand in the original's order: `t_quest_guard` below `t_quest_gate` | all that decides is made by `quest_site.h`, so the line has to stand in front of it. Of 360 headers calculated there, this one and `profile.h` do it, and `profile.h` moves two other classes |
| `t_abstract_town` | `abstract_town` | with `map_point_2d_list.h` and `adv_object_model_cache.h` behind it: type information and adjustors stand in the original's order | all that decides is made by `abstract_town.h`. Each of the three lines is needed, and in this order. Of 288 headers alone in front of it none is enough. 1 of 3,000 calculated pairs is, mostly with `t_abstract_town` or a `t_ownable_..._event` named first: one of our headers names these classes later than the original's did |
| `default_artifacts.h` | `adventure_map` | `t_adventure_map::choose_next_month_creature` (`0x004d8ef0`) is exact, and the order of the unit stays right | the function turns with the number of names in front ([leads.md](../todos/leads.md)) and fell again on 26 December, by one instruction. Of the four headers whose names the source uses without reading them, this one alone gives it; `ai_value.h` does with it or with `hero_class_properties.h`, and not alone. The flagged line that stood here before, `adventure_event_functions.h`, had gone from the source while the function was exact without it |
| `class t_artifact;` | `adv_blacksmith` | 33 adjustors and 4 pieces of type information stand as in the original | of nine other classes none does it; 162 forms tried |
| `path_search_type.h` | `overlay_adv_object_image` | 2 adjustors and 20 pieces of type information stand as in the original | the only one of 207 headers in front of the own one, and no set of library headers does it; four names of the classes of the own header would |
| `class t_window;` | `adv_dwelling` | 69 adjustors and 8 pieces of type information stand as in the original, and `t_adv_dwelling::read` (`0x0043cae0`) is exact | `adv_dwelling.h` names the class itself, behind its includes. `t_army`, `t_player` or `t_adventure_map` in its place leave one adjustor wrong |
| `class t_window;` | `adv_ferry` | 4 adjustors and 8 pieces of type information stand as in the original | other classes do the same: `t_army`, `t_player`, `t_adventure_map` |
| `class t_window;` | `adv_shrine` | 33 adjustors stand as in the original | the same. The own header behind the others does it, too, but puts an inline function elsewhere than in 2002 |
| `abstract_town.h` | `main_menu` | `.bss` has the 1,244 bytes of the original instead of 1,236, and the last guard its place | the guard needs a number of 400 to 418 or 422 to 424, and has 398: two static variables of inline functions are missing in the headers. Four more headers of the game that bring no initializer do the same |
| `abbreviate_number.h` | `combat_actor_model_cache` | the order of type information and adjustors, and the marks | one state of the compiler's memory; found by trying the small headers that the unit does not read |
| `campaign_position_choice_dialog.h` | `override_input_handler` | the order of type information and adjustors, and the marks | one state of the compiler's memory; found by trying the small headers that the unit does not read |
| `adventure_event_functions.h` | `puzzle_window` | the order of type information and adjustors, and the marks | one state of the compiler's memory; found by trying the small headers that the unit does not read |
| `abstract_file.h` | `chain_lightning` | the order of type information and adjustors, and the marks | one state of the compiler's memory; found by trying the small headers that the unit does not read |
| `abstract_adv_object_visitor.h` | `dialog_marketplace` | the order of type information and adjustors, and the marks | one state of the compiler's memory; found by trying the small headers that the unit does not read |
| `adv_actor_action.h` | `campaign_position_choice_dialog` | the order of type information and adjustors, and the marks | one state of the compiler's memory; found by trying the small headers that the unit does not read |
| `diff.h` | `adv_object_strings` | the order of type information and adjustors, and the marks | one state of the compiler's memory; found by trying the small headers that the unit does not read |
| `artifact_spell_icon.h` | `dialog_caravan_view` | the order of type information and adjustors, and the marks | one state of the compiler's memory; found by trying the small headers that the unit does not read |
| `abstract_grail_data_source.h` | `heroes4` | the order of type information and adjustors, and the marks | one state of the compiler's memory; found by trying the small headers that the unit does not read |
| `conservatory_spell_counts.h` | `new_map_dialog` | the order of type information and adjustors, and the marks | one state of the compiler's memory; found by trying the small headers that the unit does not read |
| `dialog_high_score.h` | `new_map_options_dialog` | the order of type information and adjustors, and the marks | one state of the compiler's memory; found by trying the small headers that the unit does not read |
| `actor_model.h` | `sanctuary` | the order of type information and adjustors, and the marks | one state of the compiler's memory; found by trying the small headers that the unit does not read |
| `t_named_class_1` | `spellbook_window` | a row of eight typedefs in front of `artifact_icon.h`: the six classes whose adjustors the original has in a known place, named once in that order, and the bases of two of them (3 adjustors stood elsewhere) | the classes are made together by the bodies of templates at the end of the file, and the original wants eight of them in one order: about 2,000 forms of includes and class names did not give it. The row does it also in front of `artifact_props.h`, `bitmap_layer_window.h` and `blended_bitmap_window.h`, and not in front of ten other headers |
| `q_1_name` | `scrollbar` | two `extern int` in front of `scrollbar.h` and one `#define` in front of `animation_cache.h`: 3 pieces of type information and 1 adjustor stand as in the original, and with them the 8 bytes of filler in the unit's data | calculated by `homm4 order --states`; names that nothing uses. About 660 forms of includes, own header and class names in front left one thing wrong at best |
| `surface_description.h` | `map_renderer` | `t_map_renderer::t_impl::dirty` (`0x0077ed10`) is exact, and the order of the unit stays right | the function fell by one instruction when headers lost names on 26 December; it wants a few names more in front. `script_target_type.h` does the same, and so does either in front of the own header: five forms tried, five right |
| `adv_object_strings.h` | `adv_object_type` | `read` of a `t_qualified_adv_object_type` (`0x00465e50`) is exact, and the order of the unit stays right | the function fell by one instruction when headers lost names on 26 December; it wants a few names more in front. Nine of the ten smallest headers that the unit does not read do it (not `abstract_grail_data_source.h`); 24 forms of the own header's place, of class names and of the order of the includes do not |
| `t_named_class_1` | `mana_leech` | a row of thirteen typedefs behind the includes: each class of a handler whose type information or adjustor the original has in a known place, named once in that order (4 adjustors stood elsewhere) | the classes are made together by the bodies of templates at the end of the file; 13 conditions, and `homm4 order --states` finds no state of plain names or classes of the game. The own header in other places, classes named in front, named includes and 60 small headers did not give it |
| `class t_army_dialog;` | `army_dialog` | the class and a row of eleven typedefs in front of `adventure_map_window.h`: each class of a handler whose adjustor the original has in a known place, named once in that order (4 pieces of type information and 2 adjustors stood elsewhere) | the classes are made together by the bodies of templates at the end of the file; 12 conditions, and `homm4 order --states` finds no state of plain names. The own header in other places, classes named in front, named includes and 60 small headers did not give it |
| `t_named_class_1` | `kingdom_overview_window` | a row of thirteen typedefs and two class names in front of `abstract_adventure_map.h`, in the order of the original's adjustors (6 adjustors stood elsewhere) | the same: 15 conditions on classes that the end of the file makes. The row is right in front of this header and wrong in front of the 36 others that were tried |
| `q_1_n` | `dialog_network_setup` | four `#define` between the unit's two constants and one in front of `find_next_color`: type information and adjustors stand in the original's order | calculated by `homm4 order --states`; names that nothing uses. The own header in other places, classes named in front, named includes and 60 small headers did not give it |
| `t_named_class_1` | `campaign_file_header` | a row of ten typedefs in front of `resource_directory.h`: the caches of `t_campaign_file` and `t_cross_campaign_carryover` and the classes of their data, named once in the order of the original's type information; the mark is right with it | 12 conditions; half of the classes are made by the bodies of templates at the end of the file. The own header in other places, classes named in front, named includes and 60 small headers did not give it |
| `class t_animation;` | `abstract_adv_actor` | fourteen lines in front of `abstract_adv_actor.h`: the four templates of the caches and two classes by name, then eight classes in the order of the original's type information and adjustors, four of them as typedefs; the mark is right with it, so the chosen `abstract_bitmap.h` went | all classes of the nine conditions are made by headers, and `t_abstract_adv_actor` has to lie below its base, which the header completes first. 172 forms of the own header's place, of one or two class names and of the order of the includes did not give it; the three classes of the header alone leave four to seven things wrong |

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
