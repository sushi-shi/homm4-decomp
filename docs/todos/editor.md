# The campaign editor: what to match, and in which order

[What the editor is and how big](../reference/campaign-editor.md). An object here is one source file of `src/campaign_editor/`.
The numbers are functions and bytes of the editor's alone: ordinary functions, then copies of templates; `unnamed` counts the
functions of the object that have no name in [the table](../../config/symbols/editor/functions.tsv) yet (rows with `-`, the largest
first when sorted by size). A worker takes one group, or one large object of it.

The groups go from the small objects to the large ones; [how to go on](#how-to-go-on) says what to take first. The undo actions are
classes of `campaign_doc`, and the two large files of the script editor are mostly templates (139 and 165 class names in their unnamed
namespaces).

## Where it stands

The campaign document, map window and both halves of the script editor now have sources.
Each row below records a separate VC6 comparison of one unit, including its call and data
references and exception handling. The [shared units](editor-image.md) use the same source
files as the game.

| Unit | Functions exact |
| --- | ---: |
| `editor_script_expression_subtypes` | 179 / 179 |
| `editor_script_target_names` | 5 / 5 |
| `editor_script_action_subtypes` | 269 / 269 |
| `create_script_expression` | 782 / 782 |
| `create_script_action` | 855 / 855 |
| `campaign_doc` | 311 / 313 |
| `rock_terrain` | 51 / 51 |
| `map_window` | 233 / 238 |
| `adv_object_listing_window_base` | 201 / 205 |
| `edit_adventure_map` | 499 / 499 |
| `map_renderer` | 221 / 221 |

Use the [ledger](../../config/match_baseline.editor.tsv) for the last checkpoint and
`homm4 --image editor status functions --unit UNIT --non-exact --cur` after building a unit.

### Earlier inventory

The following counts predate the map window and the script dialogs. They describe the
starting point of that work. The group tables further down are the inventory of addresses.

On 28 December 2026 11,244 of 14,161 functions were exact, 80.14% of the code: 2,862 in the units shared with the game, 8,382 in the
editor's own objects. 1,253 of these are the texts of `campaign_editor_strings`, one short function for each.

| the editor's own | objects | begun | functions | exact |
|:--|--:|--:|--:|--:|
| small own objects without templates | 78 | 78 | 1,561 | 1,376 |
| common bases and controls | 2 | 2 | 39 | 39 |
| dialogs | 15 | 15 | 1,475 | 1,466 |
| the editor's map objects | 24 | 24 | 2,871 | 2,709 |
| map window, its tools and palettes | 13 | 12 | 1,101 | 782 |
| program, document and frames | 4 | 3 | 1,745 | 1,427 |
| script editor | 6 | 2 | 2,124 | 22 |
| without a name | 58 | 38 | 702 | 453 |
| **all** | **200** | **174** | **11,618** | **8,274** |

The inventory includes template instantiations and compiler-generated functions. See
[the image notes](editor-image.md) for how the addresses of shared functions were established.

**Checking the game after a shared header changes.** VC6 can exchange two loads when the
number of preceding declarations changes. Examples include `choose_next_month_creature`
of `adventure_map` (0x4d8ef0), `dig` of `adventure_frame` (0x4ac160), `set` of
`new_map_dialog` (0x7b1c60) and `dirty` of `map_renderer` (0x77ed10). Check those
units against the game. Keep the declarations evidenced by both programs. All four
functions matched in the game with the vector set's range insertion and the bitmap copy.

## How to go on

1. **Set up.** Run `homm4 --image editor init --exe FILE` with the `campaign_editor.exe` of Complete 3.0,
   then `homm4 --image editor build --fast UNIT`. [Steps for an editor unit](../tooling/images.md).
2. **Read a function.** `homm4 --image editor sema disasm 0xADDR` shows the editor's code with its names, `sema diff` ours beside
   it, `sema xref` the callers. The bases, tables and sizes of a class are in `config/retail/editor/classes.tsv`, the controls and
   members of a dialog in `dialogs.tsv` there.
3. **Read [the leads](leads.md#the-campaign-editor)** before a new object: they say what was tried and what a class is known to hold.

The [current ledger](../../config/match_baseline.editor.tsv) and the missing-function
reports take precedence over the historical groups below. The campaign document
has two small library functions missing in its object. Check their actual owners
in the editor link. The map window and palette controls still need instruction
matches. See [the link](editor-image.md#the-link) and the
[Stingray inputs](objective-toolkit.md) for the next steps.

## small own objects without templates

77 objects, 1,389 functions, 181,764 bytes; of the editor's alone 801 ordinary functions (123,563 bytes) and 116 copies of templates (30,605 bytes).

| object | at | functions | bytes | ordinary | bytes | templates | bytes | unnamed |
|:--|:--|--:|--:|--:|--:|--:|--:|--:|
| `stdafx` (our name) | `0x637940` | 1 | 32 | 0 | 0 | 0 | 0 | 0 |
| `listbox_with_delete_handler` (our name) | `0x5caff0` | 3 | 77 | 2 | 45 | 0 | 0 | 0 |
| `editor_ownable_adv_object` (our name) | `0x580470` | 6 | 98 | 5 | 66 | 0 | 0 | 0 |
| `editor_system_adv_object` (our name) | `0x5b5fd0` | 3 | 98 | 2 | 66 | 0 | 0 | 0 |
| `focus_rect_static` (our name) | `0x5c2830` | 4 | 272 | 3 | 240 | 0 | 0 | 1 |
| `discrete_event_properties_sheet` (our name) | `0x4dae50` | 6 | 394 | 3 | 214 | 0 | 0 | 2 |
| `expansion_version_visitor` | `0x5bfdc0` | 9 | 445 | 8 | 413 | 0 | 0 | 1 |
| `editor_adv_object` (our name) | `0x53e810` | 13 | 607 | 8 | 355 | 2 | 130 | 2 |
| `editor_script_crawler` (our name) | `0x5a7470` | 11 | 629 | 10 | 597 | 0 | 0 | 0 |
| `timed_event_list_dialog` (our name) | `0x647240` | 7 | 773 | 6 | 741 | 0 | 0 | 2 |
| `script_event_properties_script_page` (our name) | `0x628060` | 8 | 781 | 6 | 719 | 0 | 0 | 2 |
| `ai_data_property_page` (our name) | `0x44e400` | 8 | 782 | 5 | 690 | 0 | 0 | 2 |
| `built_in_event_list_dialog` (our name) | `0x460d60` | 11 | 785 | 8 | 631 | 1 | 92 | 3 |
| `script_event_properties_sheet` (our name) | `0x6283a0` | 11 | 835 | 7 | 737 | 0 | 0 | 4 |
| `editor_stationary_adv_object` (our name) | `0x5b5c40` | 9 | 837 | 6 | 637 | 1 | 123 | 1 |
| `artifact_backpack_dialog` (our name) | `0x450e50` | 9 | 997 | 6 | 918 | 0 | 0 | 3 |
| `editor_coliseum` (our name) | `0x5720f0` | 10 | 1,016 | 3 | 334 | 2 | 472 | 3 |
| `editor_obelisk` (our name) | `0x57e350` | 10 | 1,016 | 3 | 334 | 2 | 472 | 3 |
| `edit_linked_object` | `0x5278d0` | 7 | 1,023 | 5 | 961 | 0 | 0 | 2 |
| `select_spell` | `0x62ba80` | 11 | 1,059 | 5 | 595 | 2 | 372 | 3 |
| `edit_placed_event_trigger` | `0x52c030` | 8 | 1,065 | 6 | 1,003 | 0 | 0 | 3 |
| `editor_adv_actor` (our name) | `0x53dea0` | 15 | 1,080 | 13 | 1,027 | 0 | 0 | 0 |
| `edit_ownable_adv_object` | `0x528440` | 8 | 1,100 | 6 | 1,038 | 0 | 0 | 3 |
| `editor_rock_terrain_wall` (our name) | `0x58a9b0` | 12 | 1,132 | 5 | 379 | 2 | 536 | 3 |
| `edit_sign` | `0x532cf0` | 7 | 1,145 | 5 | 1,083 | 0 | 0 | 1 |
| `editor_adv_artifact` (our name) | `0x53e330` | 13 | 1,149 | 4 | 376 | 2 | 472 | 3 |
| `eraser_tool_options_dialog` (our name) | `0x5bf0f0` | 12 | 1,156 | 9 | 748 | 1 | 346 | 4 |
| `editor_ownable_scriptable_stationary_adv_object` (our name) | `0x581750` | 15 | 1,190 | 11 | 1,117 | 1 | 25 | 1 |
| `new_campaign_dialog` (our name) | `0x5fffe0` | 13 | 1,196 | 8 | 946 | 1 | 88 | 3 |
| `edit_obelisk_marker` | `0x527f60` | 9 | 1,208 | 7 | 1,146 | 0 | 0 | 3 |
| `editor_ownable_scriptable_stationary_adv_object_events_page` (our name) | `0x581c10` | 5 | 1,259 | 4 | 1,227 | 0 | 0 | 1 |
| `fixed_size_docking_frame` (our name) | `0x5c22c0` | 10 | 1,336 | 6 | 792 | 3 | 512 | 2 |
| `child_frame` (our name) | `0x4928a0` | 15 | 1,319 | 10 | 858 | 2 | 376 | 1 |
| `docking_frame` (our name) | `0x4dcc20` | 12 | 1,364 | 6 | 932 | 2 | 376 | 6 |
| `convert_newlines` (our name) | `0x496ca0` | 3 | 1,376 | 2 | 1,344 | 0 | 0 | 2 |
| `mfc_file_buffer` (our name) | `0x5fa970` | 9 | 1,454 | 6 | 1,357 | 0 | 0 | 0 |
| `editor_obelisk_marker` (our name) | `0x57ed50` | 12 | 1,467 | 5 | 773 | 2 | 484 | 3 |
| `elevation_tool_options_dialog` (our name) | `0x5bd910` | 18 | 1,531 | 12 | 967 | 2 | 378 | 4 |
| `disabled_check_listbox` (our name) | `0x4d9ff0` | 14 | 1,701 | 11 | 1,663 | 0 | 0 | 8 |
| `editor_outpost` (our name) | `0x57fd20` | 14 | 1,718 | 6 | 883 | 2 | 583 | 4 |
| `edit_school` | `0x5317a0` | 13 | 1,740 | 9 | 1,551 | 0 | 0 | 3 |
| `edit_deletion_marker` | `0x519f00` | 9 | 1,796 | 6 | 1,388 | 1 | 346 | 3 |
| `discrete_event_properties_effects_page` (our name) | `0x4da6f0` | 10 | 1,814 | 8 | 1,752 | 0 | 0 | 4 |
| `select_skill` | `0x62b280` | 12 | 1,946 | 10 | 1,884 | 0 | 0 | 5 |
| `edit_ownable_scriptable_stationary_adv_object` | `0x52b830` | 12 | 1,990 | 7 | 1,724 | 1 | 144 | 3 |
| `edit_random_altar` | `0x52ed60` | 11 | 2,106 | 8 | 1,824 | 1 | 220 | 3 |
| `editor_linked_object` (our name) | `0x57d870` | 15 | 2,112 | 12 | 1,480 | 2 | 600 | 7 |
| `editor_prison` (our name) | `0x582ce0` | 17 | 2,144 | 9 | 1,003 | 3 | 931 | 3 |
| `ownable_event_properties_general_page` (our name) | `0x615300` | 3 | 56 | 2 | 48 | 0 | 0 | 3 |
| `ownable_owner_pane` (our name) | `0x615360` | 7 | 2,208 | 4 | 1,800 | 1 | 346 | 2 |
| `edit_creature_stack` | `0x5195a0` | 14 | 2,312 | 12 | 2,250 | 0 | 0 | 4 |
| `editor_army_stack` (our name) | `0x562450` | 46 | 2,343 | 19 | 2,048 | 0 | 0 | 5 |
| `linked_object_link_pane` (our name) | `0x5ca640` | 13 | 2,385 | 10 | 2,027 | 0 | 0 | 3 |
| `edit_random_dwelling` | `0x52f5d0` | 15 | 2,490 | 10 | 2,188 | 1 | 180 | 3 |
| `editor_sign` (our name) | `0x5b5370` | 50 | 2,529 | 13 | 840 | 4 | 1,163 | 7 |
| `editor_random_temple` (our name) | `0x58a040` | 47 | 2,531 | 14 | 1,166 | 3 | 921 | 4 |
| `editor_global_event` (our name) | `0x57a320` | 17 | 2,600 | 12 | 2,327 | 2 | 148 | 8 |
| `editor_adv_object_visitor` (our name) | `0x544210` | 64 | 2,675 | 55 | 1,878 | 2 | 541 | 5 |
| `editor_ownable_garrisoned_adv_object` (our name) | `0x580a90` | 26 | 2,989 | 13 | 1,625 | 4 | 928 | 7 |
| `enter_string` | `0x5bdf60` | 13 | 3,237 | 11 | 3,175 | 0 | 0 | 6 |
| `fixed_size_control_bar` | `0x5c1590` | 16 | 3,242 | 12 | 2,816 | 3 | 394 | 5 |
| `artifact_list_dialog` (our name) | `0x451c00` | 19 | 3,277 | 12 | 2,392 | 3 | 765 | 4 |
| `get_editor_army_stack_description` | `0x5c2e10` | 8 | 3,297 | 6 | 3,197 | 0 | 0 | 3 |
| `edit_shrine` | `0x531ec0` | 23 | 3,472 | 17 | 2,804 | 2 | 546 | 8 |
| `editor_army_troops` | `0x562e30` | 31 | 3,559 | 24 | 3,413 | 2 | 44 | 16 |
| `obstacle_tool_options_dialog` (our name) | `0x60de50` | 26 | 3,648 | 20 | 3,146 | 2 | 376 | 6 |
| `editor_carryover_hero` (our name) | `0x570b80` | 26 | 3,693 | 17 | 2,360 | 3 | 1,081 | 4 |
| `bad_type_dialog` | `0x454ac0` | 18 | 3,796 | 10 | 3,104 | 1 | 40 | 5 |
| `create_editor_artifact` | `0x499010` | 20 | 3,843 | 16 | 3,328 | 1 | 423 | 6 |
| `patrol_info_pane` (our name) | `0x615c50` | 15 | 3,931 | 12 | 3,523 | 1 | 346 | 6 |
| `editor_random_altar` (our name) | `0x587cd0` | 60 | 4,214 | 22 | 2,566 | 3 | 979 | 7 |
| `adv_object_palette_metagroup_page` (our name) | `0x430390` | 32 | 4,704 | 26 | 3,623 | 2 | 969 | 4 |
| `editor_conservatory` (our name) | `0x5725d0` | 42 | 4,947 | 22 | 2,705 | 7 | 1,669 | 8 |
| `editor_shrine` (our name) | `0x5b3b40` | 36 | 5,267 | 21 | 3,166 | 5 | 1,671 | 9 |
| `editor_random_monster` (our name) | `0x5888c0` | 38 | 5,285 | 21 | 3,100 | 5 | 1,671 | 9 |
| `campaign_editor` | `0x4700a0` | 62 | 8,842 | 19 | 3,915 | 31 | 4,623 | 14 |
| `editor_adv_object_type_factory` (our name) | `0x5404d0` | 62 | 15,128 | 4 | 261 | 12 | 2,658 | 51 |
| `dialog_template_data` (our name) | `0x4d5e50` | 55 | 15,138 | 37 | 11,285 | 7 | 2,300 | 42 |

## common bases and controls

2 objects, 39 functions, 8,430 bytes; of the editor's alone 27 ordinary functions (6,485 bytes) and 6 copies of templates (1,754 bytes).

| object | at | functions | bytes | ordinary | bytes | templates | bytes | unnamed |
|:--|:--|--:|--:|--:|--:|--:|--:|--:|
| `mfc_control_item_insert_failure` (our name) | `0x5f9a50` | 23 | 3,655 | 17 | 2,215 | 5 | 1,408 | 17 |
| `portrait_control` (our name) | `0x617010` | 16 | 4,775 | 10 | 4,270 | 1 | 346 | 5 |

## dialogs

15 objects, 1,463 functions, 302,928 bytes; of the editor's alone 964 ordinary functions (239,513 bytes) and 293 copies of templates (54,318 bytes).

| object | at | functions | bytes | ordinary | bytes | templates | bytes | unnamed |
|:--|:--|--:|--:|--:|--:|--:|--:|--:|
| `edit_adv_object` | `0x4e71d0` | 33 | 1,407 | 5 | 619 | 27 | 756 | 1 |
| `edit_gateway` | `0x51d8f0` | 18 | 3,527 | 10 | 2,428 | 5 | 1,007 | 5 |
| `edit_random_monster` | `0x52ffd0` | 34 | 5,892 | 20 | 4,588 | 6 | 1,062 | 10 |
| `army_troops_dialog` | `0x44ec60` | 41 | 6,781 | 28 | 5,422 | 2 | 442 | 10 |
| `edit_carryover_hero` | `0x515940` | 32 | 7,842 | 21 | 5,963 | 6 | 1,727 | 9 |
| `edit_conservatory` | `0x5178d0` | 36 | 7,181 | 29 | 6,631 | 1 | 346 | 15 |
| `edit_quest_site` | `0x52c8e0` | 69 | 8,918 | 35 | 6,488 | 18 | 1,948 | 23 |
| `edit_global_event` | `0x51e390` | 67 | 11,596 | 27 | 7,417 | 27 | 3,768 | 25 |
| `edit_garrisoned_adv_object` | `0x51a640` | 75 | 12,535 | 41 | 8,389 | 26 | 3,416 | 43 |
| `edit_ownable_event` | `0x5288b0` | 66 | 11,647 | 30 | 6,918 | 23 | 4,128 | 25 |
| `edit_army` | `0x507060` | 174 | 47,137 | 124 | 37,189 | 48 | 9,908 | 117 |
| `edit_hero` | `0x5212c0` | 121 | 25,244 | 106 | 24,125 | 6 | 878 | 47 |
| `edit_town` | `0x533190` | 159 | 27,960 | 114 | 22,275 | 42 | 5,637 | 53 |
| `edit_campaign_properties` | `0x512db0` | 51 | 10,769 | 41 | 10,442 | 8 | 287 | 22 |
| `edit_adventure_map` | `0x4e9bc0` | 499 | 116,332 | 336 | 91,132 | 158 | 25,068 | 287 |

## the editor's map objects

24 objects, 2,569 functions, 319,577 bytes; of the editor's alone 1,306 ordinary functions (214,487 bytes) and 854 copies of templates (90,961 bytes).

| object | at | functions | bytes | ordinary | bytes | templates | bytes | unnamed |
|:--|:--|--:|--:|--:|--:|--:|--:|--:|
| `editor_army_stack_equivalent` | `0x562c70` | 8 | 405 | 3 | 99 | 4 | 274 | 0 |
| `editor_deletion_marker` (our name) | `0x5767a0` | 12 | 1,685 | 2 | 72 | 5 | 1,403 | 3 |
| `editor_creature_stack` (our name) | `0x576490` | 118 | 1,691 | 18 | 867 | 0 | 0 | 3 |
| `editor_shipyard` (our name) | `0x5b32b0` | 14 | 2,055 | 2 | 66 | 6 | 1,737 | 3 |
| `editor_windmill` (our name) | `0x5bd080` | 21 | 2,104 | 7 | 115 | 6 | 1,737 | 3 |
| `editor_placed_event_trigger` (our name) | `0x582160` | 20 | 2,320 | 4 | 513 | 5 | 1,403 | 4 |
| `editor_lighthouse` (our name) | `0x57ced0` | 15 | 2,316 | 4 | 663 | 5 | 1,401 | 3 |
| `editor_gateway` (our name) | `0x5796d0` | 23 | 2,763 | 7 | 684 | 6 | 1,756 | 7 |
| `editor_weekly_material_generator` (our name) | `0x5bbfb0` | 29 | 4,015 | 10 | 1,527 | 7 | 1,974 | 6 |
| `editor_adv_object_io` | `0x53eae0` | 26 | 6,454 | 17 | 5,717 | 7 | 695 | 19 |
| `editor_abstract_scriptable_hero` (our name) | `0x53c260` | 30 | 6,954 | 19 | 4,121 | 10 | 2,801 | 14 |
| `editor_creature_dwelling` (our name) | `0x574030` | 50 | 7,147 | 28 | 4,180 | 8 | 2,369 | 12 |
| `create_default_army` | `0x497210` | 37 | 7,368 | 16 | 4,854 | 14 | 2,322 | 26 |
| `editor_garrisoned_adv_object` (our name) | `0x5776a0` | 38 | 7,904 | 23 | 6,045 | 8 | 1,470 | 16 |
| `editor_hero` (our name) | `0x57ace0` | 33 | 8,099 | 27 | 6,812 | 4 | 1,225 | 16 |
| `editor_campaign` (our name) | `0x56e7d0` | 53 | 8,721 | 38 | 8,136 | 7 | 214 | 30 |
| `editor_abstract_scriptable_army` (our name) | `0x53a2e0` | 41 | 8,750 | 26 | 6,650 | 10 | 1,981 | 20 |
| `editor_school_of_magic` (our name) | `0x595750` | 83 | 9,915 | 27 | 1,324 | 23 | 7,079 | 28 |
| `editor_army` | `0x55f880` | 64 | 10,074 | 53 | 8,603 | 5 | 1,196 | 19 |
| `editor_quest_origin_site` (our name) | `0x5838f0` | 119 | 15,678 | 69 | 12,601 | 11 | 2,187 | 37 |
| `editor_town` (our name) | `0x5b6a60` | 116 | 19,114 | 89 | 16,653 | 7 | 1,432 | 71 |
| `editor_artifact` | `0x563d00` | 775 | 38,206 | 247 | 3,086 | 526 | 35,058 | 72 |
| `editor_scenario_cut_scene_info` (our name) | `0x58af90` | 216 | 41,194 | 207 | 40,299 | 6 | 773 | 204 |
| `editor_adventure_map` | `0x544f50` | 634 | 104,805 | 363 | 80,800 | 164 | 18,474 | 481 |

## map window, its tools and palettes

13 objects, 1,101 functions, 190,329 bytes; of the editor's alone 734 ordinary functions (150,025 bytes) and 191 copies of templates (32,829 bytes).

| object | at | functions | bytes | ordinary | bytes | templates | bytes | unnamed |
|:--|:--|--:|--:|--:|--:|--:|--:|--:|
| `mini_map_window` | `0x5fe7b0` | 48 | 5,203 | 37 | 4,197 | 2 | 754 | 13 |
| `terrain_tool_options_dialog` | `0x63ff60` | 47 | 5,353 | 28 | 2,680 | 15 | 2,551 | 23 |
| `obstacle_brush_properties_dialog` (our name) | `0x608270` | 22 | 6,300 | 16 | 5,798 | 1 | 346 | 6 |
| `adv_object_palette_metagroup_window` | `0x4316d0` | 38 | 6,490 | 30 | 4,408 | 4 | 1,960 | 17 |
| `adv_object_palette_group_window` (our name) | `0x42b4a0` | 30 | 6,633 | 15 | 4,459 | 12 | 2,082 | 19 |
| `edit_adv_object_palette_dialog` | `0x4e77e0` | 37 | 8,715 | 29 | 7,690 | 3 | 882 | 21 |
| `obstacle_brush_layer_window` (our name) | `0x605950` | 62 | 10,048 | 31 | 6,727 | 12 | 2,624 | 18 |
| `adv_object_palette_window` | `0x433120` | 82 | 11,596 | 39 | 8,734 | 25 | 2,248 | 31 |
| `campaign_view` | `0x48efd0` | 129 | 12,954 | 98 | 9,816 | 16 | 2,522 | 42 |
| `adv_object_palette` (our name) | `0x426500` | 96 | 14,104 | 42 | 7,012 | 20 | 5,150 | 58 |
| `object_thumbnail_cache` | `0x601290` | 66 | 16,356 | 42 | 14,881 | 9 | 737 | 31 |
| `adv_object_listing_window_base` | `0x41b320` | 206 | 30,000 | 151 | 22,498 | 33 | 6,312 | 90 |
| `map_window` | `0x5e4250` | 238 | 56,577 | 176 | 51,125 | 39 | 4,661 | 146 |

## program, document and frames

4 objects, 1,745 functions, 194,121 bytes; of the editor's alone 350 ordinary functions (79,792 bytes) and 63 copies of templates (6,663 bytes).

| object | at | functions | bytes | ordinary | bytes | templates | bytes | unnamed |
|:--|:--|--:|--:|--:|--:|--:|--:|--:|
| `dock_bar` (our name) | `0x4db000` | 21 | 7,053 | 17 | 6,956 | 3 | 65 | 4 |
| `main_frame` (our name) | `0x5cb050` | 158 | 25,674 | 126 | 22,932 | 22 | 2,148 | 98 |
| `campaign_doc` | `0x461640` | 313 | 57,812 | 207 | 49,904 | 48 | 4,892 | 133 |
| `campaign_editor_strings` (our name) | `0x4724d0` | 1253 | 103,582 | 0 | 0 | 0 | 0 | 835 |

## script editor

6 objects, 2,124 functions, 303,883 bytes; of the editor's alone 709 ordinary functions (97,415 bytes) and 1,189 copies of templates (193,876 bytes).

| object | at | functions | bytes | ordinary | bytes | templates | bytes | unnamed |
|:--|:--|--:|--:|--:|--:|--:|--:|--:|
| `editor_script_action_factory` (our name) | `0x598700` | 40 | 1,576 | 20 | 451 | 9 | 666 | 12 |
| `editor_script_event` (our name) | `0x5a7730` | 18 | 1,698 | 13 | 1,158 | 4 | 508 | 13 |
| `editor_script_expression_subtypes` | `0x5a8150` | 184 | 43,804 | 60 | 15,769 | 103 | 25,253 | 118 |
| `editor_script_action_subtypes` | `0x598be0` | 269 | 57,454 | 130 | 29,721 | 114 | 24,101 | 134 |
| `create_script_expression` | `0x4b56c0` | 761 | 94,519 | 211 | 17,612 | 469 | 74,472 | 237 |
| `create_script_action` | `0x49a590` | 852 | 104,832 | 275 | 32,704 | 490 | 68,876 | 265 |

## without a name

57 objects, 700 functions, 106,905 bytes; of the editor's alone 251 ordinary functions (59,065 bytes) and 94 copies of templates (24,672 bytes).

| object | at | functions | bytes | ordinary | bytes | templates | bytes | unnamed |
|:--|:--|--:|--:|--:|--:|--:|--:|--:|
| `unit_1000` | `0x401000` | 1 | 32 | 0 | 0 | 0 | 0 | 0 |
| `unit_c3c0` | `0x40c3c0` | 1 | 32 | 0 | 0 | 0 | 0 | 0 |
| `unit_4e730` | `0x44e730` | 1 | 32 | 0 | 0 | 0 | 0 | 0 |
| `unit_92e30` | `0x492e30` | 1 | 32 | 0 | 0 | 0 | 0 | 0 |
| `unit_94d10` | `0x494d10` | 1 | 32 | 0 | 0 | 0 | 0 | 0 |
| `unit_94d30` | `0x494d30` | 1 | 32 | 0 | 0 | 0 | 0 | 0 |
| `unit_94d50` | `0x494d50` | 1 | 32 | 0 | 0 | 0 | 0 | 0 |
| `missile_type` | `0x5fff40` | 1 | 32 | 0 | 0 | 0 | 0 | 0 |
| `unit_215c30` | `0x615c30` | 1 | 32 | 0 | 0 | 0 | 0 | 0 |
| `unit_218690` | `0x618690` | 1 | 32 | 0 | 0 | 0 | 0 | 0 |
| `unit_22cf40` | `0x62cf40` | 1 | 32 | 0 | 0 | 0 | 0 | 0 |
| `named_event_list_dialog` (our name) | `0x5fff60` | 7 | 38 | 1 | 6 | 0 | 0 | 0 |
| `version` | `0x64ccc0` | 2 | 38 | 0 | 0 | 0 | 0 | 0 |
| `map_sizes` | `0x5e4220` | 2 | 40 | 1 | 8 | 0 | 0 | 1 |
| `random` | `0x618ac0` | 2 | 51 | 0 | 0 | 0 | 0 | 0 |
| `complex_scriptable_event_category` (our name) | `0x494d70` | 2 | 58 | 1 | 26 | 0 | 0 | 1 |
| `editor_ownable_stationary_adv_object` (our name) | `0x582110` | 3 | 66 | 2 | 34 | 0 | 0 | 1 |
| `editor_building_traits` (our name) | `0x56e770` | 3 | 82 | 2 | 50 | 0 | 0 | 2 |
| `edit_adv_spell_artifact` (our name) | `0x4e9af0` | 2 | 201 | 1 | 169 | 0 | 0 | 1 |
| `editor_hero_attribute` | `0x57cd80` | 2 | 336 | 0 | 0 | 1 | 304 | 1 |
| `temporary_file` (our name) | `0x63aa80` | 2 | 410 | 0 | 0 | 1 | 378 | 0 |
| `minimization_noticer` (our name) | `0x5ffd50` | 6 | 437 | 5 | 405 | 0 | 0 | 5 |
| `memory_buffer` | `0x5f29f0` | 2 | 442 | 0 | 0 | 0 | 0 | 0 |
| `editor_named_event` (our name) | `0x57e110` | 4 | 544 | 3 | 512 | 0 | 0 | 3 |
| `capitalize` (our name) | `0x492660` | 2 | 575 | 1 | 543 | 0 | 0 | 1 |
| `edit_obelisk` | `0x527d00` | 2 | 603 | 1 | 571 | 0 | 0 | 1 |
| `editor_player_name` (our name) | `0x582b20` | 2 | 424 | 1 | 408 | 1 | 123 | 2 |
| `obstacle_brush_layer_map` | `0x6056e0` | 2 | 624 | 1 | 592 | 0 | 0 | 1 |
| `editor_team_list` (our name) | `0x5b6050` | 3 | 643 | 2 | 611 | 0 | 0 | 2 |
| `drag_listbox` (our name) | `0x4dd1c0` | 4 | 665 | 3 | 633 | 0 | 0 | 2 |
| `editor_script_expression_factory` (our name) | `0x5a7e70` | 7 | 684 | 4 | 608 | 0 | 0 | 6 |
| `portrait_ids` (our name) | `0x618310` | 4 | 766 | 2 | 704 | 0 | 0 | 3 |
| `editor_script_action_io` (our name) | `0x598880` | 9 | 808 | 6 | 732 | 2 | 44 | 4 |
| `obstacle_paint_brush_layer_entry` (our name) | `0x60d360` | 10 | 989 | 8 | 911 | 0 | 0 | 7 |
| `prompt_for_file_name` (our name) | `0x6186b0` | 4 | 1,028 | 2 | 991 | 1 | 5 | 2 |
| `edit_prison` (our name) | `0x52c490` | 8 | 1,058 | 5 | 964 | 1 | 25 | 5 |
| `random_town_building_traits` (our name) | `0x618b60` | 11 | 1,221 | 8 | 1,079 | 0 | 0 | 8 |
| `editor_clipboard` (our name) | `0x571c70` | 33 | 1,327 | 8 | 1,103 | 0 | 0 | 3 |
| `editor_triggerable_event` (our name) | `0x5bbc40` | 63 | 1,361 | 11 | 921 | 0 | 0 | 4 |
| `editor_continuous_event` (our name) | `0x573c60` | 38 | 1,366 | 11 | 1,052 | 0 | 0 | 3 |
| `editor_obelisk_data` (our name) | `0x57e830` | 9 | 1,411 | 5 | 1,207 | 2 | 127 | 4 |
| `editor_ownable_event` (our name) | `0x5804e0` | 8 | 1,417 | 6 | 1,292 | 0 | 0 | 3 |
| `artifact_slot` (our name) | `0x4544f0` | 8 | 1,442 | 5 | 886 | 1 | 220 | 5 |
| `create_object_thumbnail` (our name) | `0x499f90` | 6 | 1,506 | 1 | 1,333 | 1 | 29 | 1 |
| `obstacle_paint_brush_list` (our name) | `0x60d790` | 14 | 1,609 | 7 | 1,331 | 1 | 90 | 9 |
| `editor_discrete_event` (our name) | `0x5770e0` | 42 | 1,751 | 14 | 1,133 | 2 | 349 | 12 |
| `editor_timed_event` (our name) | `0x5b62e0` | 6 | 1,895 | 5 | 1,863 | 0 | 0 | 3 |
| `escape_sequences` (our name) | `0x5bf5c0` | 6 | 2,010 | 4 | 1,909 | 1 | 69 | 5 |
| `editor_obelisk_reward` (our name) | `0x57f410` | 9 | 2,429 | 7 | 2,352 | 0 | 0 | 4 |
| `obelisk_color_names` (our name) | `0x6004a0` | 37 | 2,876 | 0 | 0 | 0 | 0 | 24 |
| `string_import_export` (our name) | `0x637b70` | 25 | 3,349 | 7 | 1,927 | 9 | 1,155 | 10 |
| `adv_object_palette_group` (our name) | `0x429b80` | 27 | 6,270 | 10 | 3,685 | 13 | 2,369 | 23 |
| `obstacle_paint_brush` (our name) | `0x609bc0` | 23 | 6,602 | 14 | 5,225 | 2 | 601 | 14 |
| `obstacle_paint_brush_layer` (our name) | `0x60b640` | 22 | 7,315 | 14 | 6,913 | 0 | 0 | 14 |
| `unit_21c650` | `0x61c650` | 51 | 10,023 | 21 | 5,514 | 20 | 3,162 | 37 |
| `adv_object_palette_metagroup` (our name) | `0x42cf80` | 69 | 12,932 | 15 | 3,744 | 18 | 4,217 | 30 |
| `text_tag` (our name) | `0x641590` | 72 | 23,232 | 21 | 4,937 | 18 | 11,410 | 21 |

