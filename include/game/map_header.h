// What stands in front of a map: enough to choose it from a list and to choose the players.
#ifndef MAP_HEADER_H
#define MAP_HEADER_H

#include <streambuf>
#include <string>

#include "difficulty.h"
#include "external_string.h"
#include "map_version.h"
#include "player_color.h"
#include "scenario_cut_scene_info.h"
#include "town_type_set.h"

class t_progress_handler;

extern t_external_string const k_default_loss_condition;
extern t_external_string const k_default_victory_condition;

// What a map begins with in the newest version. The numbers are bytes, a text has its length in two
// bytes in front of its letters, and what stands in brackets follows only if the flag is set:
//
//     2 version | 2 expansion | 2 size | 1 level_count | 4 terrain_random_seed | 1 player_count
//     for each player:
//         1 color | 1 can_be_human | 1 skipped | 1 version of the set, 0 | 1 alignments, a bit each
//     text name | 1 difficulty | text description
//     2 version of the teams, 0 | 1 number of teams | for each team: 1 its colors, a bit each
//     1 flag [text loss_condition] | 1 flag [text victory_condition]
//     1 standard_victory_condition | 1 flag [prologue] | 1 flag [epilogue]
//     text carryover_description | 1 is_multiplayer
class t_map_header
{
public:
	std::string               name;
	std::string               description;
	int                       version;            // from 20 to 29
	int                       expansion;          // from 28: the t_expansion_version that the map needs
	int                       size;               // rows, and columns
	int                       level_count;
	long                      terrain_random_seed;
	int                       player_count;
	int                       human_player_count; // the most that can be
	int                       human_team_count;   // teams that a human can play in
	t_difficulty              difficulty;
	std::string               victory_condition;
	std::string               loss_condition;
	bool                      standard_victory_condition;         // from 25, else true
	bool                      is_present[k_max_players];
	bool                      can_be_human[k_max_players];
	t_town_type_set           alignments[k_max_players]; // to choose from
	unsigned char             team[k_max_players];       // 255 for a color that is not present
	t_scenario_cut_scene_info prologue;           // from 24
	t_scenario_cut_scene_info epilogue;           // from 24
	std::string               carryover_description; // from 27
	bool                      is_multiplayer;         // from 29
}; // SIZE(t_map_header, 0xd8)

bool read(std::streambuf& stream, t_map_header& header, t_progress_handler* handler);

#endif
