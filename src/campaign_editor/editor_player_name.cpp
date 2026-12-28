#include "stdafx.h"

#include "editor_player_name.h"

#include "campaign_editor_strings.h"
#include "capitalize.h"
#include "external_string.h"
#include "replace_keywords.h"

VA(0x00582b20, 0x198)
std::string get_editor_player_name(t_player_color color)
{
	if (color == k_player_gray)
		return k_gray_player_name_str;

	std::string color_name = capitalize(get_player_color_name(color));

	return replace_keywords(k_player_name_fmt_str, "%color", color_name);
}
