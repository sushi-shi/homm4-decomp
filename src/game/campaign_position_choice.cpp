#include "precompiled.h"

#include "campaign_position_choice.h"

#include "enum_operators.h"
#include "streambuf_operators.h"

static u16 const k_version = 1;

t_campaign_position_choice::t_campaign_position_choice()
{
	clear();
}

void t_campaign_position_choice::clear_custom_text(t_player_color color)
{
	m_positions[color].has_custom_text = false;
	m_positions[color].name = "";
	m_positions[color].biography = "";
}

bool t_campaign_position_choice::read(std::streambuf& stream)
{
	clear();

	u16 version = get<u16>(stream);

	if (version > k_version)
		return false;
	m_is_enabled = get<u8>(stream) != 0;
	if (!m_is_enabled)
		return true;
	if (!read_string16(stream, m_text))
		return false;
	m_maximum_count = get<u8>(stream);
	for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
	{
		clear_custom_text(color);
		m_positions[color].is_enabled = get<u8>(stream) != 0;
		if (m_positions[color].is_enabled)
		{
			m_positions[color].portrait = get<i32>(stream);
			if (version >= 1)
			{
				m_positions[color].has_custom_text = get<u8>(stream) != 0;
				if (m_positions[color].has_custom_text)
				{
					if (!read_string16(stream, m_positions[color].name))
						return false;
					if (!read_string16(stream, m_positions[color].biography))
						return false;
				}
			}
		}
	}
	return true;
}

void t_campaign_position_choice::clear()
{
	m_is_enabled = false;
	m_text.erase();
	m_maximum_count = 1;
	for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
	{
		m_positions[color].is_enabled = false;
		m_positions[color].portrait = -1;
		clear_custom_text(color);
	}
}

// Never called: the functions from here on are the campaign editor's.
void t_campaign_position_choice::set_enabled(bool is_enabled)
{
	m_is_enabled = is_enabled;
}

// Never called.
void t_campaign_position_choice::set_text(std::string const& text)
{
	m_text = text;
}

// Never called.
void t_campaign_position_choice::set_custom_text(t_player_color color, std::string const& name, std::string const& biography)
{
	m_positions[color].has_custom_text = true;
	m_positions[color].name = name;
	m_positions[color].biography = biography;
}

// Never called.
void t_campaign_position_choice::set_maximum_count(u8 count)
{
	m_maximum_count = count;
}

// Never called.
void t_campaign_position_choice::set_enabled(t_player_color color, bool is_enabled)
{
	m_positions[color].is_enabled = is_enabled;
}

// Never called.
void t_campaign_position_choice::set_portrait(t_player_color color, i32 portrait)
{
	m_positions[color].portrait = portrait;
}

// Never called.
bool t_campaign_position_choice::write(std::streambuf& stream) const
{
	put(stream, k_version);
	put<u8>(stream, m_is_enabled);
	if (!m_is_enabled)
		return true;
	if (!write_string16(stream, m_text))
		return false;
	put(stream, m_maximum_count);
	for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
	{
		put<u8>(stream, is_enabled(color));
		if (is_enabled(color))
		{
			put<i32>(stream, get_portrait(color));
			put<u8>(stream, has_custom_text(color));
			if (has_custom_text(color))
			{
				if (!write_string16(stream, get_name(color)))
					return false;
				if (!write_string16(stream, get_biography(color)))
					return false;
			}
		}
	}
	return true;
}

// Never called.
bool operator==(t_campaign_position_choice const& left, t_campaign_position_choice const& right)
{
	if (left.is_enabled() != right.is_enabled())
		return false;
	if (!left.is_enabled())
		return true;
	if (left.get_text() != right.get_text())
		return false;
	if (left.get_maximum_count() != right.get_maximum_count())
		return false;
	for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
	{
		if (left.is_enabled(color) != right.is_enabled(color))
			return false;
		if (left.is_enabled(color) && left.get_portrait(color) != right.get_portrait(color))
			return false;
		if (left.has_custom_text(color) != right.has_custom_text(color))
			return false;
		if (left.has_custom_text(color))
		{
			if (left.get_name(color) != right.get_name(color))
				return false;
			if (left.get_biography(color) != right.get_biography(color))
				return false;
		}
	}
	return true;
}
