// The question that a campaign can ask before it begins: as which of several heroes to play it. A choice of two or more is
// for a game that several people play on one computer.
//
// Evidence: the constructor (0x005ad520), read (0x005ad6f0), clear (0x005ad9e0) and the dialog (0x005adc90). The name of the
// class is a proposal of the debug symbols. No name of a member is left.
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
		void clear_custom_text();

		bool        is_enabled;
		bool        has_custom_text;
		std::string name;      // these two only with custom text, else those of the portrait's hero
		std::string biography;
		int         portrait;
	};

	t_campaign_position_choice();

	void clear();
	bool read(std::streambuf& stream);

	bool          is_enabled;
	std::string   text; // of the dialog
	unsigned char maximum_count; // how many positions may be chosen
	t_position    positions[k_player_color_count];
};

// Changes who plays in setups. Returns false if the player has cancelled the dialog.
bool do_campaign_position_choice_dialog(t_campaign_position_choice const& choice, t_map_header const& header,
                                        std::vector<t_player_setup>& setups);

#endif
