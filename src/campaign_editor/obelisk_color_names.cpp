#include "stdafx.h"

#include "obelisk_color_names.h"

#include "external_string.h"

static t_external_string const k_obelisk_color_gold_str("gold.obelisk_color");
static t_external_string const k_obelisk_color_red_str("red.obelisk_color");
static t_external_string const k_obelisk_color_blue_str("blue.obelisk_color");
static t_external_string const k_obelisk_color_white_str("white.obelisk_color");
static t_external_string const k_obelisk_color_black_str("black.obelisk_color");
static t_external_string const k_obelisk_color_green_str("green.obelisk_color");
static t_external_string const k_obelisk_color_purple_str("purple.obelisk_color");
static t_external_string const k_obelisk_color_orange_str("orange.obelisk_color");
static t_external_string const k_obelisk_color_yellow_str("yellow.obelisk_color");
static t_external_string const k_obelisk_color_brown_str("brown.obelisk_color");
static t_external_string const k_obelisk_color_silver_str("silver.obelisk_color");
static t_external_string const k_obelisk_color_bronze_str("bronze.obelisk_color");

t_external_string const* const k_obelisk_color_names[k_obelisk_color_count] = {
	&k_obelisk_color_gold_str,
	&k_obelisk_color_red_str,
	&k_obelisk_color_blue_str,
	&k_obelisk_color_white_str,
	&k_obelisk_color_black_str,
	&k_obelisk_color_green_str,
	&k_obelisk_color_purple_str,
	&k_obelisk_color_orange_str,
	&k_obelisk_color_yellow_str,
	&k_obelisk_color_brown_str,
	&k_obelisk_color_silver_str,
	&k_obelisk_color_bronze_str,
};
