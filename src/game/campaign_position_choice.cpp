#include "precompiled.h"

#include "campaign_position_choice.h"

#include "enum_operators.h"
#include "streambuf_operators.h"

#include "va.h"

// Evidence: Complete has a 1 here that no code reads. The compiler does not keep a constant of the
// file that is only compared, but it keeps a member, as in t_resource_file_dir. The name is ours.
DATA(0x0097e780)
int const t_campaign_position_choice::k_version = 1;

VA(0x005ad520, 0x19b)
t_campaign_position_choice::t_campaign_position_choice()
{
	clear();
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
	m_maximum_count = get<unsigned char>(stream);
	for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
	{
		clear_custom_text(color);
		m_positions[color].is_enabled = get<unsigned char>(stream) != 0;
		if (m_positions[color].is_enabled)
		{
			m_positions[color].portrait = get<int>(stream);
			if (version >= 1)
			{
				m_positions[color].has_custom_text = get<unsigned char>(stream) != 0;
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

VA(0x005ad9e0, 0x195)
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

void t_campaign_position_choice::clear_custom_text(t_player_color color)
{
	m_positions[color].has_custom_text = false;
	m_positions[color].name = "";
	m_positions[color].biography = "";
}
