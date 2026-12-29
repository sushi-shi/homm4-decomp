#include "precompiled.h"

#include "obelisk_color_names.h"

#include "external_string.h"

namespace
{
	t_external_string const k_gold_str("gold.obelisk_color");
	t_external_string const k_red_str("red.obelisk_color");
	t_external_string const k_blue_str("blue.obelisk_color");
	t_external_string const k_white_str("white.obelisk_color");
	t_external_string const k_black_str("black.obelisk_color");
	t_external_string const k_green_str("green.obelisk_color");
	t_external_string const k_purple_str("purple.obelisk_color");
	t_external_string const k_orange_str("orange.obelisk_color");
	t_external_string const k_yellow_str("yellow.obelisk_color");
	t_external_string const k_brown_str("brown.obelisk_color");
	t_external_string const k_silver_str("silver.obelisk_color");
	t_external_string const k_bronze_str("bronze.obelisk_color");
}

t_external_string const* const k_obelisk_color_names[k_obelisk_color_count] = {
	&k_gold_str,
	&k_red_str,
	&k_blue_str,
	&k_white_str,
	&k_black_str,
	&k_green_str,
	&k_purple_str,
	&k_orange_str,
	&k_yellow_str,
	&k_brown_str,
	&k_silver_str,
	&k_bronze_str,
};
