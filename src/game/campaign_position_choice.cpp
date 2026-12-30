#include "precompiled.h"

#include "campaign_position_choice.h"

#include "enum_operators.h"
#include "streambuf_operators.h"

// Evidence: Complete has a 1 here that no code reads. The compiler does not keep a constant of the
// file that is only compared. It keeps one whose address is needed, as in put() of write(). The
// campaign editor passes two bytes of it there. The name is ours.
DATA_AT(0x0097e780)
static unsigned short const k_version = 1;

VA(0x005ad520, 0x19b)
t_campaign_position_choice::t_campaign_position_choice()
{
	clear();
}

void t_campaign_position_choice::clear_custom_help(t_player_color color)
{
	m_positions[color].has_custom_help = false;
	m_positions[color].help_balloon_text = "";
	m_positions[color].right_click_text = "";
}

VA(0x005ad6f0, 0x2e8)
bool t_campaign_position_choice::read(std::streambuf& stream)
{
	clear();

	unsigned short version = get<unsigned short>(stream);

	if (version > k_version)
		return false;
	m_is_enabled = get<unsigned char>(stream) != 0;
	if (!m_is_enabled)
		return true;
	if (!read_string16(stream, m_text))
		return false;
	m_max_human_positions = get<unsigned char>(stream);
	for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
	{
		clear_custom_help(color);
		m_positions[color].is_enabled = get<unsigned char>(stream) != 0;
		if (m_positions[color].is_enabled)
		{
			m_positions[color].portrait = get<int>(stream);
			if (version >= 1)
			{
				m_positions[color].has_custom_help = get<unsigned char>(stream) != 0;
				if (m_positions[color].has_custom_help)
				{
					if (!read_string16(stream, m_positions[color].help_balloon_text))
						return false;
					if (!read_string16(stream, m_positions[color].right_click_text))
						return false;
				}
			}
		}
	}
	return true;
}

VA(0x005ad9e0, 0x195)
void t_campaign_position_choice::clear()
{
	m_is_enabled = false;
	m_text.erase();
	m_max_human_positions = 1;
	for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
	{
		m_positions[color].is_enabled = false;
		m_positions[color].portrait = k_no_portrait;
		clear_custom_help(color);
	}
}

// Dead in retail (never called): the functions from here on are the campaign editor's.
//
// Evidence: the editor of Complete has them in this order, from 0x0048e830 to 0x0048ee50, behind
// clear(), and our source gives each byte of them. The names are ours.
void t_campaign_position_choice::set_enabled(bool is_enabled)
{
	m_is_enabled = is_enabled;
}

// Dead in retail (never called).
void t_campaign_position_choice::set_text(std::string const& text)
{
	m_text = text;
}

// Dead in retail (never called).
void t_campaign_position_choice::set_custom_help(t_player_color color, std::string const& help_balloon_text,
                                                 std::string const& right_click_text)
{
	m_positions[color].has_custom_help = true;
	m_positions[color].help_balloon_text = help_balloon_text;
	m_positions[color].right_click_text = right_click_text;
}

// Dead in retail (never called).
void t_campaign_position_choice::set_max_human_positions(unsigned char count)
{
	m_max_human_positions = count;
}

// Dead in retail (never called).
void t_campaign_position_choice::set_enabled(t_player_color color, bool is_enabled)
{
	m_positions[color].is_enabled = is_enabled;
}

// Dead in retail (never called).
void t_campaign_position_choice::set_portrait(t_player_color color, int portrait)
{
	m_positions[color].portrait = portrait;
}

// Dead in retail (never called).
bool t_campaign_position_choice::write(std::streambuf& stream) const
{
	put(stream, k_version);
	put<unsigned char>(stream, m_is_enabled);
	if (!m_is_enabled)
		return true;
	if (!write_string16(stream, m_text))
		return false;
	put(stream, m_max_human_positions);
	for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
	{
		put<unsigned char>(stream, is_enabled(color));
		if (is_enabled(color))
		{
			put<int>(stream, get_portrait(color));
			put<unsigned char>(stream, has_custom_help(color));
			if (has_custom_help(color))
			{
				if (!write_string16(stream, get_help_balloon_text(color)))
					return false;
				if (!write_string16(stream, get_right_click_text(color)))
					return false;
			}
		}
	}
	return true;
}

// Dead in retail (never called).
bool operator==(t_campaign_position_choice const& left, t_campaign_position_choice const& right)
{
	if (left.is_enabled() != right.is_enabled())
		return false;
	if (!left.is_enabled())
		return true;
	if (left.get_text() != right.get_text())
		return false;
	if (left.get_max_human_positions() != right.get_max_human_positions())
		return false;
	for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
	{
		if (left.is_enabled(color) != right.is_enabled(color))
			return false;
		if (left.is_enabled(color) && left.get_portrait(color) != right.get_portrait(color))
			return false;
		if (left.has_custom_help(color) != right.has_custom_help(color))
			return false;
		if (left.has_custom_help(color))
		{
			if (left.get_help_balloon_text(color) != right.get_help_balloon_text(color))
				return false;
			if (left.get_right_click_text(color) != right.get_right_click_text(color))
				return false;
		}
	}
	return true;
}
