#include "precompiled.h"

#include "campaign_position_choice.h"

#include "enum_operators.h"
#include "streambuf_operators.h"

#include "va.h"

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

	if (version > 1)
		return false;
	is_enabled = get<char>(stream) != 0;
	if (!is_enabled)
		return true;
	if (!read_string16(stream, text))
		return false;
	maximum_count = get<unsigned char>(stream);
	for (t_player_color color = k_player_red; color < k_player_color_count; enum_incr(color))
	{
		t_position& position = positions[color];

		position.clear_custom_text();
		position.is_enabled = get<char>(stream) != 0;
		if (position.is_enabled)
		{
			position.portrait = get<int>(stream);
			if (version >= 1)
			{
				position.has_custom_text = get<char>(stream) != 0;
				if (position.has_custom_text)
				{
					if (!read_string16(stream, position.name))
						return false;
					if (!read_string16(stream, position.biography))
						return false;
				}
			}
		}
	}
	return true;
}

// Evidence: 92.96%. The inline budget says that the original spends 20 tuples or more besides clear_custom_text (54) here.
// With them only the operands of one address stand the other way round, as they do in the constructor (99.76%). In read
// (98.86%) every call agrees, but the first loop counts with the address of the portrait, ours with that of the name.
VA(0x005ad9e0, 0x195)
void t_campaign_position_choice::clear()
{
	is_enabled = false;
	text.erase();
	maximum_count = 1;
	for (t_player_color color = k_player_red; color < k_player_color_count; enum_incr(color))
	{
		positions[color].is_enabled = false;
		positions[color].portrait = -1;
		positions[color].clear_custom_text();
	}
}

void t_campaign_position_choice::t_position::clear_custom_text()
{
	has_custom_text = false;
	name = "";
	biography = "";
}
