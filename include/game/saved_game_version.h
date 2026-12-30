// The versions of the format of a saved game. A name says what came with that version. The players,
// the objects and the creatures have versions of their own, in the sources that read them.
//
// What the game has for files from before k_oldest_saved_game_version is never reached.
#ifndef SAVED_GAME_VERSION_H
#define SAVED_GAME_VERSION_H

#include "fixed_ints.h"

i32 const k_oldest_saved_game_version = 12;

i32 const k_saved_game_version_with_rock_terrain = 2;
i32 const k_saved_game_version_with_new_terrain_types = 3;
i32 const k_last_saved_game_version_without_skipped_byte = 3; // nothing says what it was
i32 const k_saved_game_version_with_bridges = 5;
i32 const k_last_saved_game_version_without_script_variables = 5;
i32 const k_saved_game_version_with_events = 6;
i32 const k_last_saved_game_version_without_deletion_markers = 6;
i32 const k_saved_game_version_with_separate_event_lists = 8;
i32 const k_saved_game_version_with_obelisk_markers = 9;
i32 const k_saved_game_version_with_obelisk_data = 10;
i32 const k_saved_game_version_with_qualified_object_type = 11;
i32 const k_saved_game_version_with_allowed_lists = 13; // of artifacts, heroes, skills and spells
i32 const k_saved_game_version_with_tile_visibility = 14;
i32 const k_saved_game_version_with_ai_data = 15;
i32 const k_saved_game_version_with_conditions = 16; // the texts for victory and defeat
i32 const k_saved_game_version_with_shroud_transitions = 17;
i32 const k_saved_game_version_with_monthly_creatures = 18;
i32 const k_last_saved_game_version_without_placed_events = 18;
i32 const k_saved_game_version_with_caravans = 20;
i32 const k_saved_game_version_with_global_ids = 21;
i32 const k_first_saved_game_version_with_states_last = 21; // the states of the objects behind the events of the replay
i32 const k_last_saved_game_version_with_states_last = 22;
i32 const k_saved_game_version_with_difficulty = 22;
i32 const k_saved_game_version_with_turn_limit = 23; // of a kind that nothing reads any more
i32 const k_saved_game_version_with_states_first = 23;
i32 const k_saved_game_version_with_global_id_counter = 24;
i32 const k_saved_game_version_with_paired_gates = 25;
i32 const k_saved_game_version_with_replay_buffers = 26;
i32 const k_saved_game_version_with_event_ticks = 27;
i32 const k_saved_game_version_with_ai_importance = 28; // of the artifacts, parchments and scrolls
i32 const k_saved_game_version_with_removed_states = 28; // of the objects that an event removes
i32 const k_saved_game_version_with_cut_scenes = 29;
i32 const k_saved_game_version_with_valid_difficulty = 29;
i32 const k_saved_game_version_with_campaign = 30; // before, the name of a file
i32 const k_saved_game_version_with_bridges_in_events = 30;
i32 const k_saved_game_version_with_multi_scenario = 31;
i32 const k_saved_game_version_with_carryover = 32;
i32 const k_saved_game_version_with_guards_can_move = 33;
i32 const k_saved_game_version_with_combat = 34;
i32 const k_saved_game_version_with_standard_victory_option = 35;
i32 const k_saved_game_version_with_anti_stealth = 36;
i32 const k_saved_game_version_with_neutral_turn = 37;
i32 const k_saved_game_version_with_carry_out_data = 38;
i32 const k_saved_game_version_with_defeated_heroes = 39;
i32 const k_saved_game_version_with_obelisk_treasures = 41;
i32 const k_saved_game_version_with_path_version = 42;
i32 const k_saved_game_version_with_completed_obelisks = 43;
i32 const k_saved_game_version_with_scenario_scores = 44; // only this one
i32 const k_saved_game_version_with_player_conditions = 46; // the texts for each player
i32 const k_saved_game_version_with_obelisk_artifacts = 47;
i32 const k_saved_game_version_with_players = 48; // in the header
i32 const k_saved_game_version_with_teams = 49; // and with alignments and conditions, in the header
i32 const k_first_saved_game_version_with_skipped_number = 50; // nothing says what it was
i32 const k_last_saved_game_version_with_skipped_number = 51;
i32 const k_saved_game_version_with_turn_duration = 51; // in milliseconds
i32 const k_saved_game_version_with_turn_time = 53;
i32 const k_saved_game_version_with_object_states = 54; // of all that an event can change
i32 const k_saved_game_version_with_caravan_caches = 54;
i32 const k_saved_game_version_with_player_replays = 54; // the replay buffers belong to the players
i32 const k_saved_game_version_with_new_model_flag = 55;
i32 const k_saved_game_version_with_password = 56;
i32 const k_saved_game_version_with_expansion = 57;
i32 const k_saved_game_version_with_position_choice = 58;

#endif
