// The versions of the formats that the campaign editor writes and the game reads: a
// campaign, a map, the cells of a map, and the data of its objects. Each counts for itself:
// a campaign and a map have one number in front, and each object has one of its own. A name
// says what came with that version.
#ifndef MAP_VERSION_H
#define MAP_VERSION_H

#include "fixed_ints.h"

// The head of a campaign, whose maps are compressed for themselves.
i32 const k_campaign_version_with_description = 1;
i32 const k_campaign_version_with_carryover = 2;
i32 const k_campaign_version_with_position_choice = 3;

// The game reads a map from k_oldest_map_header_version on; what it has for older ones is never
// reached. The campaign editor meets those in old campaigns, which say the version of their maps.
i32 const k_map_version_with_wide_size = 1; // before, one byte for the size
i32 const k_map_version_with_vertex_heights = 2;
i32 const k_map_version_with_object_data = 4;
i32 const k_map_version_with_army_data = 5;
i32 const k_map_version_with_rock_terrain = 6;
i32 const k_map_version_with_player_list = 7;
i32 const k_map_version_with_new_terrain_types = 8;
i32 const k_map_version_with_timed_events = 9;
i32 const k_map_version_with_script_events = 10;
i32 const k_map_version_with_separate_event_lists = 11; // before, the triggerable and the continuous events in one
i32 const k_map_version_with_placed_events = 12;
i32 const k_map_version_with_obelisk_data = 13;
i32 const k_map_version_with_qualified_object_type = 14;
i32 const k_map_version_with_description = 15;
i32 const k_map_version_with_player_options = 16;
i32 const k_map_version_with_teams = 17;
i32 const k_map_version_with_custom_lists = 18; // of the artifacts, heroes, skills and spells that are allowed
i32 const k_map_version_with_tile_visibility = 19;
i32 const k_map_version_with_custom_conditions = 20;
i32 const k_map_version_with_cut_scenes = 21;
i32 const k_map_version_with_carryover_artifacts = 22;
i32 const k_map_version_with_ai_importance = 23;
i32 const k_map_version_with_cut_scenes_in_header = 24;
i32 const k_map_version_with_standard_victory_option = 25;
i32 const k_map_version_with_anti_stealth = 26;
i32 const k_map_version_with_carryover_description = 27;
i32 const k_map_version_with_expansion = 28;
i32 const k_map_version_with_multiplayer = 29;
i32 const k_oldest_map_header_version = 20;
i32 const k_current_map_version = k_map_version_with_multiplayer;

// A cell, in a map, in a saved game and in the ground of a combat: t_abstract_tile::read. Maps and
// saved games do not have this number; it follows from their own.
i32 const k_original_tile_version = 0;
i32 const k_tile_version_with_rock_terrain = 1;
i32 const k_tile_version_with_new_terrain_types = 2;
i32 const k_tile_version_with_visibility = 3;
i32 const k_tile_version_with_anti_stealth = 4;
i32 const k_current_tile_version = k_tile_version_with_anti_stealth;

i32 const k_army_map_version_with_owner = 2;
i32 const k_army_map_version_with_all_stacks = 3; // before, a flag says that only the first one follows
i32 const k_army_map_version_with_patrol = 4;
i32 const k_army_map_version_with_optional_patrol = 5; // a flag says whether there is one
i32 const k_army_map_version_with_events = 6;
i32 const k_army_map_version_with_boat = 7;
i32 const k_army_map_version_with_ai_importance = 8;
i32 const k_army_map_version_with_start_creatures = 9;

i32 const k_hero_map_version_with_artifacts = 2;
i32 const k_hero_map_version_with_skills = 3;
i32 const k_hero_map_version_with_spells = 4;
i32 const k_hero_map_version_with_level = 5; // and with the bonuses
i32 const k_hero_map_version_with_events = 8;
i32 const k_hero_map_version_with_ai_importance = 9;
i32 const k_hero_map_version_with_small_bonuses = 10; // attack and defense in one byte each
i32 const k_oldest_hero_map_version = k_hero_map_version_with_events;

// What all towns have in common. The game reads it from version 6 on.
i32 const k_abstract_town_map_version_with_owner = 1;
i32 const k_abstract_town_map_version_with_garrison = 2; // and with the name
i32 const k_abstract_town_map_version_with_buildings = 3;
i32 const k_abstract_town_map_version_with_separate_event_lists = 6;
i32 const k_abstract_town_map_version_with_school_skills = 7;
i32 const k_abstract_town_map_version_with_ai_importance = 8;
i32 const k_oldest_abstract_town_map_version = k_abstract_town_map_version_with_separate_event_lists;

// In front of that a town has a version of its own; before these it is the
// version of the common part.
i32 const k_town_map_version_with_spells = 4;
i32 const k_random_town_map_version_with_link = 7;

i32 const k_garrison_map_version_with_owner = 1;
i32 const k_garrison_map_version_with_garrison = 2; // and with the events

i32 const k_dwelling_map_version_with_events = 2;
i32 const k_random_dwelling_map_version_with_link = 2;
i32 const k_random_dwelling_map_version_with_events = 3;

i32 const k_random_monster_map_version_with_link = 1;
i32 const k_random_monster_map_version_with_events = 2;
i32 const k_random_monster_map_version_with_patrol = 3;
i32 const k_random_monster_map_version_with_strength = 4;

i32 const k_shrine_map_version_with_spells = 1;
i32 const k_shrine_map_version_with_spell_set_version = 2;
i32 const k_random_shrine_map_version_with_link = 3; // the first two are those of a shrine

#endif
