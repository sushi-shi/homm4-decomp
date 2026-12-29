// The versions of the format of a saved game. A name says what came with that version. The players,
// the objects and the creatures have versions of their own, in the sources that read them.
//
// What the game has for files from before k_oldest_saved_game_version is never reached.
//
// Evidence: the file and all names are ours; they say what the readers do with an older file. The
// debug map has the words in get_tile_version_from_saved_game_version.
#ifndef SAVED_GAME_VERSION_H
#define SAVED_GAME_VERSION_H

int const k_oldest_saved_game_version = 12;

int const k_saved_game_version_with_rock_terrain = 2;
int const k_saved_game_version_with_new_terrain_types = 3;
int const k_last_saved_game_version_without_skipped_byte = 3; // nothing says what it was
int const k_saved_game_version_with_bridges = 5;
int const k_last_saved_game_version_without_script_variables = 5;
int const k_saved_game_version_with_events = 6;
int const k_last_saved_game_version_without_deletion_markers = 6;
int const k_saved_game_version_with_separate_event_lists = 8;
int const k_saved_game_version_with_obelisk_markers = 9;
int const k_saved_game_version_with_obelisk_data = 10;
int const k_saved_game_version_with_qualified_object_type = 11;
int const k_saved_game_version_with_allowed_lists = 13; // of artifacts, heroes, skills and spells
int const k_saved_game_version_with_tile_visibility = 14;
int const k_saved_game_version_with_ai_data = 15;
int const k_saved_game_version_with_conditions = 16; // the texts for victory and defeat
int const k_saved_game_version_with_shroud_transitions = 17;
int const k_saved_game_version_with_monthly_creatures = 18;
int const k_last_saved_game_version_without_placed_events = 18;
int const k_saved_game_version_with_caravans = 20;
int const k_saved_game_version_with_global_ids = 21;
int const k_first_saved_game_version_with_states_last = 21; // the states of the objects behind the events of the replay
int const k_last_saved_game_version_with_states_last = 22;
int const k_saved_game_version_with_difficulty = 22;
int const k_saved_game_version_with_turn_limit = 23; // of a kind that nothing reads any more
int const k_saved_game_version_with_states_first = 23;
int const k_saved_game_version_with_global_id_counter = 24;
int const k_saved_game_version_with_paired_gates = 25;
int const k_saved_game_version_with_replay_buffers = 26;
int const k_saved_game_version_with_event_ticks = 27;
int const k_saved_game_version_with_ai_importance = 28; // of the artifacts, parchments and scrolls
int const k_saved_game_version_with_removed_states = 28; // of the objects that an event removes
int const k_saved_game_version_with_cut_scenes = 29;
int const k_saved_game_version_with_valid_difficulty = 29;
int const k_saved_game_version_with_campaign = 30; // before, the name of a file
int const k_saved_game_version_with_bridges_in_events = 30;
int const k_saved_game_version_with_multi_scenario = 31;
int const k_saved_game_version_with_carryover = 32;
int const k_saved_game_version_with_guards_can_move = 33;
int const k_saved_game_version_with_combat = 34;
int const k_saved_game_version_with_standard_victory_option = 35;
int const k_saved_game_version_with_anti_stealth = 36;
int const k_saved_game_version_with_neutral_turn = 37;
int const k_saved_game_version_with_carry_out_data = 38;
int const k_saved_game_version_with_defeated_heroes = 39;
int const k_saved_game_version_with_obelisk_treasures = 41;
int const k_saved_game_version_with_path_version = 42;
int const k_saved_game_version_with_completed_obelisks = 43;
int const k_saved_game_version_with_scenario_scores = 44; // only this one
int const k_saved_game_version_with_player_conditions = 46; // the texts for each player
int const k_saved_game_version_with_obelisk_artifacts = 47;
int const k_saved_game_version_with_players = 48; // in the header
int const k_saved_game_version_with_teams = 49; // and with alignments and conditions, in the header
int const k_first_saved_game_version_with_skipped_number = 50; // nothing says what it was
int const k_last_saved_game_version_with_skipped_number = 51;
int const k_saved_game_version_with_turn_duration = 51; // in milliseconds
int const k_saved_game_version_with_turn_time = 53;
int const k_saved_game_version_with_object_states = 54; // of all that an event can change
int const k_saved_game_version_with_caravan_caches = 54;
int const k_saved_game_version_with_player_replays = 54; // the replay buffers belong to the players
int const k_saved_game_version_with_new_model_flag = 55;
int const k_saved_game_version_with_password = 56;
int const k_saved_game_version_with_expansion = 57;
int const k_saved_game_version_with_position_choice = 58;

#endif
