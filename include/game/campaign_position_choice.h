// The question that a campaign can ask before it begins: as which of several heroes to play it. A
// choice of two or more is for a game that several people play on one computer.
#ifndef CAMPAIGN_POSITION_CHOICE_H
#define CAMPAIGN_POSITION_CHOICE_H

#include <streambuf>
#include <string>

#include "fixed_ints.h"
#include "player_color.h"

class t_campaign_position_choice
{
public:
	t_campaign_position_choice();

	void clear();
	void clear_custom_text(t_player_color color);
	bool read(std::streambuf& stream);
	void set_custom_text(t_player_color color, std::string const& name, std::string const& biography);
	void set_enabled(bool is_enabled);
	void set_enabled(t_player_color color, bool is_enabled);
	void set_maximum_count(u8 count);
	void set_portrait(t_player_color color, i32 portrait);
	void set_text(std::string const& text);
	bool write(std::streambuf& stream) const;

	std::string const& get_biography(t_player_color color) const
	{
		return m_positions[color].biography;
	}
	u8 get_maximum_count() const
	{
		return m_maximum_count;
	}
	std::string const& get_name(t_player_color color) const
	{
		return m_positions[color].name;
	}
	i32 get_portrait(t_player_color color) const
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
		i32         portrait;
	};

	bool          m_is_enabled;
	std::string   m_text; // of the dialog
	u8 m_maximum_count; // how many positions may be chosen
	t_position    m_positions[k_max_players];
};

bool operator==(t_campaign_position_choice const& left, t_campaign_position_choice const& right);

inline bool operator!=(t_campaign_position_choice const& left, t_campaign_position_choice const& right)
{
	return !(left == right);
}

#endif
