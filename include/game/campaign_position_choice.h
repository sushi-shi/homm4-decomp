// The question that a campaign can ask before it begins: as which of several heroes to play it. A
// choice of two or more is for a game that several people play on one computer.
#ifndef CAMPAIGN_POSITION_CHOICE_H
#define CAMPAIGN_POSITION_CHOICE_H

#include <streambuf>
#include <string>

#include "player_color.h"

// The author of the campaign has not chosen the portrait of the position.
int const k_no_portrait = -1;

class t_campaign_position_choice
{
public:
	t_campaign_position_choice();

	void clear();
	void clear_custom_help(t_player_color color);
	bool read(std::streambuf& stream);
	void set_custom_help(t_player_color color, std::string const& help_balloon_text, std::string const& right_click_text);
	void set_enabled(bool is_enabled);
	void set_enabled(t_player_color color, bool is_enabled);
	void set_max_human_positions(unsigned char count);
	void set_portrait(t_player_color color, int portrait);
	void set_text(std::string const& text);
	bool write(std::streambuf& stream) const;

	std::string const& get_right_click_text(t_player_color color) const
	{
		return m_positions[color].right_click_text;
	}
	unsigned char get_max_human_positions() const
	{
		return m_max_human_positions;
	}
	std::string const& get_help_balloon_text(t_player_color color) const
	{
		return m_positions[color].help_balloon_text;
	}
	int get_portrait(t_player_color color) const
	{
		return m_positions[color].portrait;
	}
	std::string const& get_text() const
	{
		return m_text;
	}
	// False if both texts are the name of the portrait's hero.
	bool has_custom_help(t_player_color color) const
	{
		return m_positions[color].has_custom_help;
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
		bool        has_custom_help;
		std::string help_balloon_text; // these two only with custom help
		std::string right_click_text;
		int         portrait;
	};

	bool          m_is_enabled;
	std::string   m_text; // of the dialog
	unsigned char m_max_human_positions; // how many positions may be chosen
	t_position    m_positions[k_max_players];
};

bool operator==(t_campaign_position_choice const& left, t_campaign_position_choice const& right);

inline bool operator!=(t_campaign_position_choice const& left, t_campaign_position_choice const& right)
{
	return !(left == right);
}

#endif
