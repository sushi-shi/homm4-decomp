#include "precompiled.h"

#include "player_color.h"

#include "external_string.h"
#include "va.h"

#include <assert.h>

DATA(0x0098ebb8)
extern char const* const k_player_color_keyword[k_player_color_count + 1] =
{
	"red",
	"blue",
	"green",
	"orange",
	"purple",
	"teal",
	"gray"
};

VA(0x007e5720, 0x388)
std::string get_player_color_name(t_player_color color)
{
	assert(color >= 0 && color <= k_player_neutral);

	DATA(0x00ac1420)
	static t_external_string const k_color_name[k_player_color_count + 1] =
	{
		t_external_string("red.color"),
		t_external_string("blue.color"),
		t_external_string("green.color"),
		t_external_string("orange.color"),
		t_external_string("purple.color"),
		t_external_string("teal.color"),
		t_external_string("gray.color")
	};
	return k_color_name[color];
}
