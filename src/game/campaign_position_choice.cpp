#include "precompiled.h"

#include "campaign_position_choice.h"

#include "enum_operators.h"
#include "streambuf_operators.h"
#include "va.h"

namespace
{
	int const k_current_version = 1;
}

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

	if (version > k_current_version)
		return false;
	is_enabled = get<unsigned char>(stream) != 0;
	if (!is_enabled)
		return true;
	if (!read_string16(stream, text))
		return false;
	count = get<unsigned char>(stream);

	for (t_player_color i = t_player_color(0); i < k_player_color_count; enum_incr(i))
	{
		positions[i].clear_text();
		positions[i].can_be_chosen = get<unsigned char>(stream) != 0;
		if (!positions[i].can_be_chosen)
			continue;
		positions[i].portrait = get<int>(stream);
		if (version >= 1)
		{
			positions[i].has_own_text = get<unsigned char>(stream) != 0;
			if (positions[i].has_own_text)
			{
				if (!read_string16(stream, positions[i].biography))
					return false;
				if (!read_string16(stream, positions[i].name))
					return false;
			}
		}
	}
	return true;
}

VA(0x005ad9e0, 0x195)
void t_campaign_position_choice::clear()
{
	is_enabled = false;
	text.erase();
	count = 1;
	for (t_player_color i = t_player_color(0); i < k_player_color_count; enum_incr(i))
	{
		positions[i].can_be_chosen = false;
		positions[i].portrait = -1;
		positions[i].clear_text();
	}
}
