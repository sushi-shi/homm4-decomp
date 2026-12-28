// The question that a campaign can ask before it begins: as which of several heroes to play it. A
// choice of two or more is for a game that several people play on one computer.
//
// Evidence: the constructor (0x005ad520), read (0x005ad6f0), clear (0x005ad9e0) and the dialog
// (0x005adc90). The name of the class is a proposal of the debug symbols. No name of a member is
// left. That there are getters: a test of a member at offset 0 would be cmp byte ptr [ebx], 0, and
// the dialog loads the byte first, as the compiler does for the result of a getter. That they and
// clear_custom_text take the color: the inline budgets of the dialog and of clear agree only so.
#ifndef CAMPAIGN_POSITION_CHOICE_H
#define CAMPAIGN_POSITION_CHOICE_H

#include <streambuf>
#include <string>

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
	void set_maximum_count(unsigned char count);
	void set_portrait(t_player_color color, int portrait);
	void set_text(std::string const& text);
	bool write(std::streambuf& stream) const;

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
	}; // SIZE(t_position, 0x28)

	bool          m_is_enabled;
	std::string   m_text; // of the dialog
	unsigned char m_maximum_count; // how many positions may be chosen
	t_position    m_positions[k_max_players];
};

bool operator==(t_campaign_position_choice const& left, t_campaign_position_choice const& right);

// Evidence: the two comparisons in the campaign editor fit a call through
// operator!=. The debug map has no name for the inline function.
inline bool operator!=(t_campaign_position_choice const& left, t_campaign_position_choice const& right)
{
	return !(left == right);
}

#endif
