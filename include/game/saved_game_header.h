// What stands in front of a saved game: enough to choose it from a list and to start it.
//
// Evidence: t_adventure_map::write fills all fields, and its constructor takes seven of them. Only the names of the
// structure and of the two functions with the stream are known.
#ifndef SAVED_GAME_HEADER_H
#define SAVED_GAME_HEADER_H

#include <streambuf>
#include <string>

#include "campaign_file_ref.h"
#include "difficulty.h"
#include "player_color.h"
#include "town_type.h"

class t_progress_handler;

struct t_saved_game_header
{
	t_town_type         alignments[k_player_color_count];    // from 49, else k_town_none
	bool                unknown_18[k_player_color_count];    // from 48
	std::string         unknown_20;                          // from 49
	std::string         unknown_30;                          // from 49
	bool                guards_can_move;                     // from 33, else true
	bool                is_eliminated[k_player_color_count]; // from 48
	bool                is_network_game;                     // from 48
	int                 level_count;
	std::string         description;
	int                 player_count;
	t_campaign_file_ref campaign; // from 30: older games have the name of a file
	std::string         map_name;
	int                 scenario_number; // from 30: of the campaign
	int                 unknown_78;
	bool                unknown_7c;                       // from 31
	bool                unknown_7d;                       // from 56
	bool                is_present[k_player_color_count]; // from 48
	t_difficulty        difficulty;                       // from 29
	int                 id;                               // a random number
	int                 size;                             // rows, and columns
	int                 teams[k_player_color_count];      // from 49, else 1
	unsigned int        unknown_a8;                       // from 51
	int                 version;                          // from 12 to 58
	unsigned int        unknown_b0;                       // from 57
};

int  get_saved_game_version();
bool read(std::streambuf& stream, t_saved_game_header& header, t_progress_handler* handler);
bool write(std::streambuf& stream, t_saved_game_header const& header);

#endif
