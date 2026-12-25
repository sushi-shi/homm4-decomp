// The question that a campaign can ask before it begins: as which of several heroes to play it. A
// choice of two or more is for a game that several people play on one computer.
#ifndef CAMPAIGN_POSITION_CHOICE_H
#define CAMPAIGN_POSITION_CHOICE_H

#include <streambuf>
#include <string>
#include <vector>

#include "player_color.h"

class t_map_header;
struct t_player_setup;

class t_campaign_position_choice
{
public:
	t_campaign_position_choice();

	void clear();
	bool read(std::streambuf& stream);

	std::string const& get_biography(t_player_color color) const
	{
		return m_positions[color].biography;
	}
	unsigned char get_maximum_count() const
	{
		return m_maximum_count;
	}
	std::string const& get_name(t_player_color color) const
	{
		return m_positions[color].name;
	}
	int get_portrait(t_player_color color) const
	{
		return m_positions[color].portrait;
	}
	std::string const& get_text() const
	{
		return m_text;
	}
	// False if the name and the biography are those of the portrait's hero.
	bool has_custom_text(t_player_color color) const
	{
		return m_positions[color].has_custom_text;
	}
	bool is_enabled() const
	{
		return m_is_enabled;
	}
	bool is_enabled(t_player_color color) const
	{
		return m_positions[color].is_enabled;
	}

private:
	struct t_position
	{
		bool        is_enabled;
		bool        has_custom_text;
		std::string name; // these two only with custom text
		std::string biography;
		int         portrait;
	};

	void clear_custom_text(t_player_color color);

	static int const k_version;

	bool          m_is_enabled;
	std::string   m_text; // of the dialog
	unsigned char m_maximum_count; // how many positions may be chosen
	t_position    m_positions[k_max_players];
};

// Changes who plays in setups. Returns false if the player has cancelled the dialog.
bool do_campaign_position_choice_dialog(t_campaign_position_choice const& choice, t_map_header const& header,
                                        std::vector<t_player_setup>& setups);

#endif
