#include "precompiled.h"

#include "script_player_boolean_expression.h"

#include "adventure_map.h"
#include "army_array.h"
#include "hero.h"
#include "player.h"
#include "script_context.h"
#include "script_targeting.h"
#include "streambuf_operators.h"
#include "town.h"

bool t_script_player_boolean_expression::evaluate(t_expression_context_hero const& context) const
{
	assert(context.adventure_map != NULL);

	t_player const* player = select_player_by_target(get_target(), context.adventure_map, NULL, context.player, context.other_player);

	return do_evaluate(context.adventure_map, player);
}

bool t_script_player_boolean_expression::evaluate(t_expression_context_town const& context) const
{
	assert(context.adventure_map != NULL);

	t_player const* player = select_player_by_target(get_target(), context.adventure_map, context.object,
                                                  context.army != NULL ? context.army->get_owner() : NULL,
                                                  context.other_player);

	return do_evaluate(context.adventure_map, player);
}

bool t_script_player_boolean_expression::evaluate(t_expression_context_object const& context) const
{
	assert(context.adventure_map != NULL);

#if HOMM4_FIX_BUGS
	t_player const* player = select_player_by_target(get_target(), context.adventure_map, context.object, 0, 0);
#else
	t_player const* player = select_player_by_target(get_target(), context.adventure_map, NULL, NULL, NULL);
#endif

	return do_evaluate(context.adventure_map, player);
}

bool t_script_player_boolean_expression::evaluate(t_expression_context_army const& context) const
{
	assert(context.adventure_map != NULL);

	t_player const* player = select_player_by_target(get_target(), context.adventure_map, NULL, context.player, context.other_player);

	return do_evaluate(context.adventure_map, player);
}

bool t_script_player_boolean_expression::evaluate(t_expression_context_global const& context) const
{
	assert(context.adventure_map != NULL);

	t_player const* player = select_player_by_target(get_target(), context.adventure_map, NULL, NULL, NULL);

	return do_evaluate(context.adventure_map, player);
}

bool t_script_player_is_computer::do_evaluate(t_adventure_map const* map, t_player const* player) const
{
	if (player == NULL)
		return false;
	return player->is_computer();
}

bool t_script_player_is_human::do_evaluate(t_adventure_map const* map, t_player const* player) const
{
	if (player == NULL)
		return false;
	return !player->is_computer();
}

bool t_script_player_is_eliminated::do_evaluate(t_adventure_map const* map, t_player const* player) const
{
	if (player == NULL)
		return false;
	return player->is_eliminated();
}

bool t_script_player_is_alignment::do_evaluate(t_adventure_map const* map, t_player const* player) const
{
	if (player == NULL)
		return false;
	return player->get_alignment() == get_alignment();
}

bool t_script_player_is_alignment::read_from_map(std::streambuf& stream, i32 version)
{
	if (!t_script_player_boolean_expression::read_from_map(stream, version))
		return false;
	m_alignment = static_cast<t_town_type>(get<u8>(stream));
	return m_alignment >= 0 && m_alignment < k_town_type_count;
}

bool t_script_player_is_alignment::read(std::streambuf& stream, i32 version)
{
	if (!t_script_player_boolean_expression::read(stream, version))
		return false;
	m_alignment = get<t_town_type>(stream);
	return m_alignment >= 0 && m_alignment < k_town_type_count;
}

bool t_script_player_is_alignment::write(std::streambuf& stream) const
{
	if (!t_script_player_boolean_expression::write(stream))
		return false;
	put(stream, m_alignment);
	return true;
}

// Where there is no player, the color is gray, that of what nobody owns.
bool t_script_player_is_color::do_evaluate(t_adventure_map const* map, t_player const* player) const
{
	t_player_color color = get_color();

	if (player == NULL)
		return color == k_player_gray;
	return player->get_color() == color;
}

bool t_script_player_is_color::read_from_map(std::streambuf& stream, i32 version)
{
	if (!t_script_player_boolean_expression::read_from_map(stream, version))
		return false;
	m_color = static_cast<t_player_color>(get<u8>(stream));
	return m_color >= 0 && m_color < k_player_color_count;
}

bool t_script_player_is_color::read(std::streambuf& stream, i32 version)
{
	if (!t_script_player_boolean_expression::read(stream, version))
		return false;
	m_color = get<t_player_color>(stream);
	return m_color >= 0 && m_color < k_player_color_count;
}

bool t_script_player_is_color::write(std::streambuf& stream) const
{
	if (!t_script_player_boolean_expression::write(stream))
		return false;
	put(stream, m_color);
	return true;
}

// Only the heroes of the armies count, not those in towns, garrisons and caravans.
bool t_script_player_owns_hero::do_evaluate(t_adventure_map const* map, t_player const* player) const
{
	if (player == NULL)
		return false;

	t_hero const* hero = map->get_mapped_hero(m_hero_name);

	if (hero == NULL)
		return false;

	t_army_array const* armies = player->get_armies();

	if (armies == NULL)
		return false;

	i32 count = armies->size();

	for (i32 i = 0; i < count; i++)
	{
		t_army const* army = (*armies)[i].get();

		if (army == NULL)
			continue;

		t_creature_array const& creatures = army->get_creatures();

		for (i32 j = 0; j < t_creature_array::k_size; j++)
		{
			if (creatures[j].get_hero() == hero)
				return true;
		}
	}
	return false;
}

bool t_script_player_owns_hero::read_from_map(std::streambuf& stream, i32 version)
{
	return t_script_player_boolean_expression::read_from_map(stream, version) && read_string16(stream, m_hero_name);
}

bool t_script_player_owns_hero::read(std::streambuf& stream, i32 version)
{
	if (!t_script_player_boolean_expression::read(stream, version))
		return false;
	return read_string16(stream, m_hero_name);
}

bool t_script_player_owns_hero::write(std::streambuf& stream) const
{
	if (!t_script_player_boolean_expression::write(stream))
		return false;
	return write_string16(stream, m_hero_name);
}

bool t_script_player_owns_town::do_evaluate(t_adventure_map const* map, t_player const* player) const
{
	if (player == NULL)
		return false;

	t_town const* town = map->get_mapped_town(m_town_name);

	return town != NULL ? town->get_owner() == player : false;
}

bool t_script_player_owns_town::read_from_map(std::streambuf& stream, i32 version)
{
	return t_script_player_boolean_expression::read_from_map(stream, version) && read_string16(stream, m_town_name);
}

bool t_script_player_owns_town::read(std::streambuf& stream, i32 version)
{
	if (!t_script_player_boolean_expression::read(stream, version))
		return false;
	return read_string16(stream, m_town_name);
}

bool t_script_player_owns_town::write(std::streambuf& stream) const
{
	if (!t_script_player_boolean_expression::write(stream))
		return false;
	return write_string16(stream, m_town_name);
}
