// What stands in front of a map: enough to choose it from a list and to choose the players.
#ifndef MAP_HEADER_H
#define MAP_HEADER_H

#include <streambuf>
#include <string>

#include "difficulty.h"
#include "external_string.h"
#include "player_color.h"
#include "scenario_cut_scene_info.h"
#include "town_type_set.h"

class t_progress_handler;

extern t_external_string const k_default_loss_condition;
extern t_external_string const k_default_victory_condition;

class t_map_header
{
public:
	std::string               name;
	std::string               description;
	int                       version;            // from 20 to 29
	int                       expansion;          // from 28: the addition to the game that the map needs
	int                       size;               // rows, and columns
	int                       level_count;
	unsigned int              terrain_random_seed;
	int                       player_count;
	int                       human_player_count; // the most that can be
	int                       human_team_count;   // teams that a human can play in
	int                       difficulty;
	std::string               victory_condition;
	std::string               loss_condition;
	bool                      standard_victory_condition;         // from 25, else true
	bool                      is_present[k_player_color_count];
	bool                      can_be_human[k_player_color_count];
	t_town_type_set           alignments[k_player_color_count]; // to choose from
	unsigned char             team[k_player_color_count];       // 255 for a color that is not present
	t_scenario_cut_scene_info prologue;           // from 24
	t_scenario_cut_scene_info epilogue;           // from 24
	std::string               carryover_description; // from 27
	bool                      is_multiplayer;         // from 29
};

bool read(std::streambuf& stream, t_map_header& header, t_progress_handler* handler);

#endif
