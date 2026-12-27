// The numbers of the editor's own commands. The names are ours: the original header is lost. A
// command of a menu has the name of its item; the commands of MFC's own range have MFC's names,
// from afxres.h. The script itself still has numbers for dialogs and controls.
#ifndef RESOURCE_H
#define RESOURCE_H

// The three states of a check box in t_disabled_check_listbox.
#define IDI_CHECK_LISTBOX_UNCHECKED                  278
#define IDI_CHECK_LISTBOX_CHECKED                    279
#define IDI_CHECK_LISTBOX_DISABLED                   280

// Dialogs, and the controls that the sources name. Developer Studio counts them on by itself, so a
// number can belong to controls of several dialogs.
#define IDD_NEW_CAMPAIGN                             252
#define IDD_TERRAIN_TOOL                             255
#define IDD_ELEVATION_TOOL                           256
#define IDD_SHRINE_PROPERTIES                        257
#define IDD_OWNABLE_PROPERTIES                       258
#define IDD_SELECT_SPELL                             260
#define IDD_CREATE_ARTIFACT                          261
#define IDD_CREATURE_STACK_PROPERTIES                262
#define IDD_ARTIFACT_BACKPACK                        263
#define IDD_SELECT_SKILL                             270
#define IDD_GATEWAY_PROPERTIES                       319
#define IDD_DELETION_MARKER_PROPERTIES               320
#define IDD_SIGN_PROPERTIES                          355
#define IDD_SCHOOL_PROPERTIES                        357
#define IDD_PLACED_EVENT_TRIGGER_PROPERTIES          358
#define IDD_RANDOM_SHRINE_PROPERTIES                 359
#define IDD_LINKED_OBJECT_PROPERTIES                 360
#define IDD_RANDOM_ALTAR_PROPERTIES                  361
#define IDD_OBELISK_MARKER_PROPERTIES                364
#define IDD_BAD_TYPE                                 374
#define IDD_OWNABLE_OWNER                            383
#define IDD_LINKED_OBJECT_LINK                       392
#define IDD_PATROL_INFO                              400
#define IDD_NEW_MAP                                  403
#define IDD_AI_DATA_PROPERTY_PAGE                    408
#define IDD_ENTER_STRING                             412

#define IDC_NEW_MAP_SMALL                            1000
#define IDC_NEW_MAP_MEDIUM                           1001
#define IDC_NEW_MAP_LARGE                            1002
#define IDC_NEW_MAP_EXTRA_LARGE                      1003
#define IDC_NEW_MAP_TWO_LEVEL                        1004
#define IDC_TERRAIN_TYPE                             1010
#define IDC_SMALL_BRUSH                              1012
#define IDC_MEDIUM_BRUSH                             1013
#define IDC_LARGE_BRUSH                              1014
#define IDC_EXTRA_LARGE_BRUSH                        1015
#define IDC_ELEVATION_DISTANCE                       1016
#define IDC_SPELLS                                   1017
#define IDC_ELEVATION_BRUSH_SIZE                     1017
#define IDC_TERRAIN_TYPE_LABEL                       1018
#define IDC_OWNER_NO_PLAYER                          1020
#define IDC_OWNER_RED                                1021
#define IDC_OWNER_BLUE                               1022
#define IDC_OWNER_GREEN                              1023
#define IDC_OWNER_ORANGE                             1024
#define IDC_OWNER_PURPLE                             1025
#define IDC_OWNER_TEAL                               1026
#define IDC_NAME                                     1028
#define IDC_ARTIFACT_LIST                            1032
#define IDC_CREATURE_TYPE                            1033
#define IDC_CREATURE_QUANTITY                        1034
#define IDC_CREATURE_QUANTITY_SPIN                   1035
#define IDC_NEW_BUTTON                                1037
#define IDC_REMOVE_BUTTON                             1038
#define IDC_REMOVE_ALL_BUTTON                        1039
#define IDC_CREATURE_CUSTOM_QUANTITY                 1040
#define IDC_PANE                                     1041
#define IDC_SELECT_SKILL_SKILLS                      1067
#define IDC_SELECT_SKILL_BASIC                       1068
#define IDC_EDIT_BUTTON                               1076
#define IDC_PATROL_GUARD                             1093
#define IDC_PATROL_WANDER                            1094
#define IDC_PATROL_RADIUS_SLIDER                     1095
#define IDC_PATROL_RADIUS                            1096
#define IDC_PATROL_MIN_RADIUS                        1097
#define IDC_PATROL_MAX_RADIUS                        1098
#define IDC_CUSTOM_PATROL                            1099
#define IDC_PATROL_TYPE_LABEL                        1100
#define IDC_PATROL_RADIUS_LABEL                      1101
#define IDC_CREATE_ARTIFACT_AMOUNT                   1166
#define IDC_RANDOM_NAME                              1182
#define IDC_CUSTOM_NAME                              1183
#define IDC_DELETION_MARKER_NAME                     1185
#define IDC_EVENT_LIST                               1194
#define IDC_EVENT_NAME                               1195
#define IDC_MESSAGE                                  1251
#define IDC_SCHOOL_SKILLS                            1252
#define IDC_LINK_TOWN_NAME                           1256
#define IDC_LINK_NONE                                1257
#define IDC_LINK_TOWN                                1258
#define IDC_LINK_PLAYER                              1259
#define IDC_LINK_PLAYER_COLOR                        1260
#define IDC_SKILLS                                   1261
#define IDC_OBELISK_MARKER_RADIUS                    1264
#define IDC_CREATE_ARTIFACT_AMOUNT_LABEL             1278
#define IDC_YES_ALL                                  1280
#define IDC_BAD_TYPE_MESSAGE                         1281
#define IDC_BAD_TYPE_ICON                            1282
#define IDC_NEW_CAMPAIGN_SINGLE_SCENARIO             1363
#define IDC_NEW_CAMPAIGN_MULTI_SCENARIO              1364
#define IDC_AI_IMPORTANCE                            1380
#define IDC_ENTER_STRING_PROMPT                      1398
#define IDC_ENTER_STRING_TEXT                        1399

#define ID_VIEW_TILE_GRID                            32771
#define ID_TOOLS_SELECTION_TOOL                      32786
#define ID_TOOLS_TERRAIN_TOOL                        32787
#define ID_VIEW_UNDERGROUND                          32798
#define ID_VIEW_MINI_MAP                             32801
#define ID_VIEW_OBJECT_PALETTES                      32802
#define ID_EDIT_DELETE                               32815
#define ID_VIEW_TOOL_OPTIONS                         32816
#define ID_TOOLS_ELEVATION_TOOL                      32817
#define ID_TOOLS_ROAD_TOOL                           32818
#define ID_EDIT_PROPERTIES                           32819
#define ID_VIEW_ANIMATION                            32821
#define ID_TOOLS_ROCK_TERRAIN_TOOL                   32823
#define ID_TOOLS_ERASER                              32828
#define ID_VIEW_PASSABILITY                          32860
#define ID_CAMPAIGN_REMOVE_SCENARIO                  32862
#define ID_CAMPAIGN_NEW_SCENARIO                     32865
#define ID_CAMPAIGN_MAP_PROPERTIES                   32866
#define ID_CAMPAIGN_MOVE_SCENARIO_FORWARD            32867
#define ID_CAMPAIGN_MOVE_SCENARIO_BACKWARD           32868
#define ID_CAMPAIGN_IMPORT_SCENARIO                  32869
#define ID_CAMPAIGN_EXPORT_SCENARIO                  32870
#define ID_CAMPAIGN_CAMPAIGN_PROPERTIES              32873
#define ID_FILE_IMPORT_TEXT                          32874
#define ID_FILE_EXPORT_TEXT                          32875
#define ID_CAMPAIGN_ADD_SECOND_LEVEL                 32883
#define ID_EDIT_FIND_PREVIOUS                        32885
#define ID_EDIT_FIND_NEXT                            32887
#define ID_TOOLS_FOREST_MOUNTAIN_TOOL                32889

#endif
