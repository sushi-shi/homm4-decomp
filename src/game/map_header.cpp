#include "precompiled.h"

#include "map_header.h"

#include <algorithm>
#include <limits>

#include "difficulty.h"
#include "enum_operators.h"
#include "expansion_version.h"
#include "external_string.h"
#include "progress_handler.h"
#include "streambuf_bitset.h"
#include "streambuf_operators.h"

namespace
{
	i32 const k_team_version = 0;

	i32 const k_progress = 12;
}

t_external_string const k_default_loss_condition("default_loss_condition");
t_external_string const k_default_victory_condition("default_victory_condition");

bool read(std::streambuf& stream, t_map_header& header, t_progress_handler* handler)
{
	i32            i;
	t_player_color color;

	header.version = get<u16>(stream);
	if (header.version < k_oldest_map_header_version || header.version > k_current_map_version)
		return false;
	if (header.version >= k_map_version_with_expansion)
		header.expansion = get<u16>(stream);
	else
		header.expansion = k_original_game;
	header.size = get<u16>(stream);
	header.level_count = get<u8>(stream);
	header.terrain_random_seed = get<i32>(stream);
	std::fill_n(header.is_present, sizeof(header.is_present), false);
	std::fill_n(header.can_be_human, sizeof(header.can_be_human), false);
	header.player_count = get<u8>(stream);
	header.human_player_count = 0;
	if (header.player_count <= 0 || header.player_count > k_max_players)
		return false;
	for (i = 0; i < header.player_count; i++)
	{
		color = t_player_color(get<u8>(stream));
		if (color < 0 || color >= k_max_players)
			return false;
		header.is_present[color] = true;
		header.can_be_human[color] = get<u8>(stream) != 0;
		get<u8>(stream); // skipped; 0 for nearly all colors, also for those that only the computer plays
		header.alignments[color].read(stream);
		if (header.can_be_human[color])
			header.human_player_count++;
	}
	if (header.human_player_count == 0)
		return false;
	if (!read_string16(stream, header.name))
		return false;
	header.difficulty = static_cast<t_difficulty>(get<u8>(stream));
	if (header.difficulty < 0 || header.difficulty >= k_difficulty_count)
		return false;
	if (!read_string16(stream, header.description))
		return false;

	for (color = k_player_red; color < k_max_players; enum_incr(color))
		header.team[color] = std::numeric_limits<u8>::max();
	header.human_team_count = 0;

	i32 team_version = get<u16>(stream);

	if (team_version > k_team_version)
		return false;

	u8 team_count = get<u8>(stream);
	u8 team = 0;

	while (team < team_count)
	{
		bool                       has_human = false;
		std::bitset<k_max_players> members = get_bitset<k_max_players>(stream);

		for (color = k_player_red; color < k_max_players; enum_incr(color))
		{
			if (members[color])
			{
				if (header.team[color] != std::numeric_limits<u8>::max())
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
			if (header.team[i] == std::numeric_limits<u8>::max())
				return false;
		}
		else
		{
			if (header.team[i] != std::numeric_limits<u8>::max())
				return false;
		}
	}

	bool has_loss_condition = get<u8>(stream) != 0;

	if (has_loss_condition)
	{
		if (!read_string16(stream, header.loss_condition))
			return false;
	}
	else
		header.loss_condition = k_default_loss_condition;

	bool has_victory_condition = get<u8>(stream) != 0;

	if (has_victory_condition)
	{
		if (!read_string16(stream, header.victory_condition))
			return false;
	}
	else
		header.victory_condition = k_default_victory_condition;
	if (header.version >= k_map_version_with_standard_victory_option)
		header.standard_victory_condition = get<i8>(stream) != 0;
	else
		header.standard_victory_condition = true;
	if (header.version >= k_map_version_with_cut_scenes_in_header)
	{
		if (get<u8>(stream) != 0)
			if (!header.prologue.read_from_map(stream))
				return false;
		if (get<u8>(stream) != 0)
			if (!header.epilogue.read_from_map(stream))
				return false;
	}
	else
	{
		header.prologue = t_scenario_cut_scene_info();
		header.epilogue = t_scenario_cut_scene_info();
	}
	if (header.version >= k_map_version_with_carryover_description)
	{
		if (!read_string16(stream, header.carryover_description))
			return false;
	}
	else
		header.carryover_description = std::string();
	if (header.version < k_map_version_with_multiplayer)
		header.is_multiplayer = false;
	else
		header.is_multiplayer = get<u8>(stream) != 0;
	if (handler != NULL)
		handler->increment(k_progress);
	return true;
}
