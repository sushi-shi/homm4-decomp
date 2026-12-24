// A campaign can let the player choose with which of its heroes to begin.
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
		void clear_text()
		{
			has_own_text = false;
			biography = "";
			name = "";
		}

		bool        can_be_chosen;
		bool        has_own_text;    // else the name and the biography that belong to the portrait
		std::string biography;
		std::string name;
		int         portrait;        // -1 for none
	};

	t_campaign_position_choice();

	void clear();
	bool read(std::streambuf& stream);

	bool          is_enabled;
	std::string   text;              // over the portraits
	unsigned char count;             // how many can be chosen
	t_position    positions[k_player_color_count];
};

// Returns false if the player has cancelled the dialog.
bool do_campaign_position_choice_dialog(t_campaign_position_choice const& choice, t_map_header const& header,
                                        std::vector<t_player_setup>& setups);

#endif
