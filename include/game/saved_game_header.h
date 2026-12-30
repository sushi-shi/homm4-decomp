// What stands in front of a saved game: enough to choose it from a list and to start it.
#ifndef SAVED_GAME_HEADER_H
#define SAVED_GAME_HEADER_H

#include <streambuf>
#include <string>

#include "fixed_ints.h"
#include "campaign_file_ref.h"
#include "difficulty.h"
#include "player_color.h"
#include "saved_game_version.h"
#include "town_type.h"

class t_progress_handler;

struct t_saved_game_header
{
	t_town_type         alignments[k_max_players];    // from 49, else k_town_none
	bool                can_be_human[k_max_players];  // from 48
	std::string         loss_condition;               // from 49
	std::string         victory_condition;            // from 49
	bool                guards_can_move;              // from 33, else true
	bool                is_eliminated[k_max_players]; // from 48
	bool                is_network_game;              // from 48
	i32                 level_count;
	std::string         description;
	t_difficulty        map_difficulty;
	t_campaign_file_ref campaign;                     // from 30: older games have the name of a file
	std::string         map_name;
	i32                 scenario_number;              // from 30: of the campaign
	i32                 terrain_random_seed;
	bool                is_multi_scenario;            // from 31
	bool                is_password_protected;        // from 56
	bool                is_present[k_max_players];    // from 48
	t_difficulty        player_difficulty;            // from 29
	i32                 random_seed;                  // where the random numbers of the game go on
	i32                 size;                         // rows, and columns
	i32                 teams[k_max_players];         // from 49, else 1
	i32                 turn_duration;                // from 51: in milliseconds, 0 without a limit
	i32                version;                       // from 12 to 58
	// That it is long like the version is ours, not proven.
	i32                expansion;                     // from 57
};

i32  get_saved_game_version();
bool read(std::streambuf& stream, t_saved_game_header& header, t_progress_handler* handler);
bool write(std::streambuf& stream, t_saved_game_header const& header);

#endif
