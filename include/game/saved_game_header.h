// What stands in front of a saved game: enough to choose it from a list and to start it.
//
// Evidence: t_adventure_map::write fills all fields, and its constructor takes seven of them. Only
// the names of the structure and of the two functions with the stream are known.
//
// Evidence: the types of version, random_seed, turn_duration, expansion and map_difficulty follow
// from t_adventure_map::read, whose inliner counts each conversion to int, and from the write of
// dialog_file, which makes a temporary only for a value that is no long.
#ifndef SAVED_GAME_HEADER_H
#define SAVED_GAME_HEADER_H

#include <streambuf>
#include <string>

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
	int                 level_count;
	std::string         description;
	t_difficulty        map_difficulty;
	t_campaign_file_ref campaign;                     // from 30: older games have the name of a file
	std::string         map_name;
	int                 scenario_number;              // from 30: of the campaign
	int                 terrain_random_seed;
	bool                is_multi_scenario;            // from 31
	bool                is_password_protected;        // from 56
	bool                is_present[k_max_players];    // from 48
	t_difficulty        player_difficulty;            // from 29
	int                 random_seed;                  // where the random numbers of the game go on
	int                 size;                         // rows, and columns
	int                 teams[k_max_players];         // from 49, else 1
	int                 turn_duration;                // from 51: in milliseconds, 0 without a limit
	// Evidence: long, although read() takes an int from the stream: with an int member the compiler
	// copies other helpers into t_adventure_map::read.
	long                version;                      // from 12 to 58
	// Evidence: not an int, for write() makes a copy of it, and the Mac version has put<int> there.
	// t_adventure_map::initialize takes the same type: with an int there the Chinese edition gets
	// another t_adventure_map::read. That it is long like the version is chosen, not proven;
	// expansion_version.h says why it is no t_expansion_version.
	long                expansion;                    // from 57
}; // SIZE(t_saved_game_header, 0xb4)

int  get_saved_game_version();
bool read(std::streambuf& stream, t_saved_game_header& header, t_progress_handler* handler);
bool write(std::streambuf& stream, t_saved_game_header const& header);

#endif
