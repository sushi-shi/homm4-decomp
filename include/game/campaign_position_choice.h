// The question that a campaign can ask before it begins: as which player, or with which creatures, to play it.
//
// Evidence: partial, from the constructors (0x005ad520 and 0x005ad6c0) and clear (0x005ad9e0).
#ifndef CAMPAIGN_POSITION_CHOICE_H
#define CAMPAIGN_POSITION_CHOICE_H

#include <streambuf>
#include <string>
#include <vector>

#include "player_color.h"

class t_map_header;
struct t_player_setup;

struct t_campaign_position_choice
{
	struct t_position
	{
		t_position();
		~t_position();

		bool        unknown_0;
		bool        unknown_1;
		std::string unknown_4;
		std::string unknown_14;
		int         unknown_24;
	};

	t_campaign_position_choice();

	void clear();
	bool read(std::streambuf& stream);

	bool        is_enabled;
	std::string unknown_4;
	bool        unknown_14;
	t_position  positions[k_player_color_count];
};

// Returns false if the player has cancelled the dialog.
bool do_campaign_position_choice_dialog(t_campaign_position_choice const& choice, t_map_header const& header,
                                        std::vector<t_player_setup>& setups);

#endif
