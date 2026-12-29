#include "precompiled.h"

#include "map_header.h"

#include <algorithm>
#include <limits>

#include "difficulty.h"
#include "enum_operators.h"
#include "external_string.h"
#include "progress_handler.h"
#include "streambuf_bitset.h"
#include "streambuf_operators.h"

namespace
{
	int const k_oldest_version = 20;
	int const k_version_with_cut_scenes = 24;
	int const k_version_with_standard_victory_condition = 25;
	int const k_version_with_carryover_description = 27;
	int const k_version_with_expansion = 28;
	int const k_version_with_multiplayer = 29;
	int const k_current_version = 29;

	int const k_team_version = 0;

	int const k_progress = 12;
}

DATA_AT(0x00abe5c0)
t_external_string const k_default_loss_condition("default_loss_condition");
DATA_AT(0x00abe5a8)
t_external_string const k_default_victory_condition("default_victory_condition");

VA(0x0077a420, 0x884)
bool read(std::streambuf& stream, t_map_header& header, t_progress_handler* handler)
{
	int            i;
	t_player_color color;

	header.version = get<unsigned short>(stream);
	if (header.version < k_oldest_version || header.version > k_current_version)
		return false;
	if (header.version >= k_version_with_expansion)
		header.expansion = get<unsigned short>(stream);
	else
		header.expansion = 0;
	header.size = get<unsigned short>(stream);
	header.level_count = get<unsigned char>(stream);
	header.terrain_random_seed = get<long>(stream);
	std::fill_n(header.is_present, sizeof(header.is_present), false);
	std::fill_n(header.can_be_human, sizeof(header.can_be_human), false);
	header.player_count = get<unsigned char>(stream);
	header.human_player_count = 0;
	if (header.player_count <= 0 || header.player_count > k_max_players)
		return false;
	for (i = 0; i < header.player_count; i++)
	{
		color = t_player_color(get<unsigned char>(stream));
		if (color < 0 || color >= k_max_players)
			return false;
		header.is_present[color] = true;
		header.can_be_human[color] = get<unsigned char>(stream) != 0;
		get<unsigned char>(stream); // skipped; 0 for nearly all colors, also for those that only the computer plays
		header.alignments[color].read(stream);
		if (header.can_be_human[color])
			header.human_player_count++;
	}
	if (header.human_player_count == 0)
		return false;
	if (!read_string16(stream, header.name))
		return false;
	header.difficulty = static_cast<t_difficulty>(get<unsigned char>(stream));
	if (header.difficulty < 0 || header.difficulty >= k_difficulty_count)
		return false;
	if (!read_string16(stream, header.description))
		return false;

	for (color = k_player_red; color < k_max_players; enum_incr(color))
		header.team[color] = std::numeric_limits<unsigned char>::max();
	header.human_team_count = 0;

	int team_version = get<unsigned short>(stream);

	if (team_version > k_team_version)
		return false;

	unsigned char team_count = get<unsigned char>(stream);
	unsigned char team = 0;

	while (team < team_count)
	{
		bool                       has_human = false;
		std::bitset<k_max_players> members = get_bitset<k_max_players>(stream);

		for (color = k_player_red; color < k_max_players; enum_incr(color))
		{
			if (members[color])
			{
				if (header.team[color] != std::numeric_limits<unsigned char>::max())
					return false;
				header.team[color] = team;
				if (header.can_be_human[color])
					has_human = true;
			}
		}
		if (has_human)
			header.human_team_count++;
		team++;
	}
	for (i = 0; i < k_max_players; i++)
	{
		if (header.is_present[i])
		{
			if (header.team[i] == std::numeric_limits<unsigned char>::max())
				return false;
		}
		else
		{
			if (header.team[i] != std::numeric_limits<unsigned char>::max())
				return false;
		}
	}

	bool has_loss_condition = get<unsigned char>(stream) != 0;

	if (has_loss_condition)
	{
		if (!read_string16(stream, header.loss_condition))
			return false;
	}
	else
		header.loss_condition = k_default_loss_condition;

	bool has_victory_condition = get<unsigned char>(stream) != 0;

	if (has_victory_condition)
	{
		if (!read_string16(stream, header.victory_condition))
			return false;
	}
	else
		header.victory_condition = k_default_victory_condition;
	if (header.version >= k_version_with_standard_victory_condition)
		header.standard_victory_condition = get<signed char>(stream) != 0;
	else
		header.standard_victory_condition = true;
	if (header.version >= k_version_with_cut_scenes)
	{
		if (get<unsigned char>(stream) != 0)
			if (!header.prologue.read_from_map(stream))
				return false;
		if (get<unsigned char>(stream) != 0)
			if (!header.epilogue.read_from_map(stream))
				return false;
	}
	else
	{
		header.prologue = t_scenario_cut_scene_info();
		header.epilogue = t_scenario_cut_scene_info();
	}
	if (header.version >= k_version_with_carryover_description)
	{
		if (!read_string16(stream, header.carryover_description))
			return false;
	}
	else
		header.carryover_description = std::string();
	if (header.version < k_version_with_multiplayer)
		header.is_multiplayer = false;
	else
		header.is_multiplayer = get<unsigned char>(stream) != 0;
	if (handler != NULL)
		handler->increment(k_progress);
	return true;
}
