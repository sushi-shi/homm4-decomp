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

VA(0x00830e40, 0x33)
bool t_script_player_boolean_expression::evaluate(t_expression_context_hero const& context) const
{
	assert(context.adventure_map != NULL);

	t_player const* player = select_player_by_target(get_target(), context.adventure_map, NULL, context.player, context.other_player);

	return do_evaluate(context.adventure_map, player);
}

VA(0x00830e80, 0x4b)
bool t_script_player_boolean_expression::evaluate(t_expression_context_town const& context) const
{
	assert(context.adventure_map != NULL);

	t_player const* player = select_player_by_target(get_target(), context.adventure_map, context.object,
	                                                 context.army != NULL ? context.army->get_owner() : NULL,
	                                                 context.other_player);

	return do_evaluate(context.adventure_map, player);
}

VA(0x00830ed0, 0x2d)
bool t_script_player_boolean_expression::evaluate(t_expression_context_object const& context) const
{
	assert(context.adventure_map != NULL);

	t_player const* player = select_player_by_target(get_target(), context.adventure_map, NULL, NULL, NULL);

	return do_evaluate(context.adventure_map, player);
}

VA(0x00830f00, 0x33)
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

VA(0x00830f40, 0x16)
bool t_script_player_is_computer::do_evaluate(t_adventure_map const* map, t_player const* player) const
{
	if (player == NULL)
		return false;
	return player->is_computer();
}

VA(0x00830f60, 0x1f)
bool t_script_player_is_human::do_evaluate(t_adventure_map const* map, t_player const* player) const
{
	if (player == NULL)
		return false;
	return !player->is_computer();
}

VA(0x00830f80, 0x15)
bool t_script_player_is_eliminated::do_evaluate(t_adventure_map const* map, t_player const* player) const
{
	if (player == NULL)
		return false;
	return player->is_eliminated();
}

VA(0x00830fa0, 0x21)
bool t_script_player_is_alignment::do_evaluate(t_adventure_map const* map, t_player const* player) const
{
	if (player == NULL)
		return false;
	return player->get_alignment() == get_alignment();
}

VA(0x00830fd0, 0xef)
bool t_script_player_is_alignment::read_from_map(std::streambuf& stream, int version)
{
	if (!t_script_player_boolean_expression::read_from_map(stream, version))
		return false;
	m_alignment = static_cast<t_town_type>(get<unsigned char>(stream));
	return m_alignment >= 0 && m_alignment < k_town_type_count;
}

VA(0x008310c0, 0x8f)
bool t_script_player_is_alignment::read(std::streambuf& stream, int version)
{
	if (!t_script_player_boolean_expression::read(stream, version))
		return false;
	m_alignment = get<t_town_type>(stream);
	return m_alignment >= 0 && m_alignment < k_town_type_count;
}

VA(0x00831150, 0xcc)
bool t_script_player_is_alignment::write(std::streambuf& stream) const
{
	if (!t_script_player_boolean_expression::write(stream))
		return false;
	put(stream, m_alignment);
	return true;
}

// Where there is no player, the color is gray, that of what nobody owns.
VA(0x00831220, 0x28)
bool t_script_player_is_color::do_evaluate(t_adventure_map const* map, t_player const* player) const
{
	t_player_color color = get_color();

	if (player == NULL)
		return color == k_player_gray;
	return player->get_color() == color;
}

VA(0x00831250, 0xef)
bool t_script_player_is_color::read_from_map(std::streambuf& stream, int version)
{
	if (!t_script_player_boolean_expression::read_from_map(stream, version))
		return false;
	m_color = static_cast<t_player_color>(get<unsigned char>(stream));
	return m_color >= 0 && m_color < k_player_color_count;
}

VA(0x00831340, 0x8f)
bool t_script_player_is_color::read(std::streambuf& stream, int version)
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
VA(0x008313d0, 0x9e)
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

	int count = armies->size();

	for (int i = 0; i < count; i++)
	{
		t_army const* army = (*armies)[i].get();

		if (army == NULL)
			continue;

		t_creature_array const& creatures = army->get_creatures();

		for (int j = 0; j < t_creature_array::k_size; j++)
		{
			if (creatures[j].get_hero() == hero)
				return true;
		}
	}
	return false;
}

bool t_script_player_owns_hero::read_from_map(std::streambuf& stream, int version)
{
	return t_script_player_boolean_expression::read_from_map(stream, version) && read_string16(stream, m_hero_name);
}

VA(0x00831470, 0x52)
bool t_script_player_owns_hero::read(std::streambuf& stream, int version)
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

VA(0x008314d0, 0x44)
bool t_script_player_owns_town::do_evaluate(t_adventure_map const* map, t_player const* player) const
{
	if (player == NULL)
		return false;

	t_town const* town = map->get_mapped_town(m_town_name);

	return town != NULL ? town->get_owner() == player : false;
}

bool t_script_player_owns_town::read_from_map(std::streambuf& stream, int version)
{
	return t_script_player_boolean_expression::read_from_map(stream, version) && read_string16(stream, m_town_name);
}

bool t_script_player_owns_town::read(std::streambuf& stream, int version)
{
	if (!t_script_player_boolean_expression::read(stream, version))
		return false;
	return read_string16(stream, m_town_name);
}

VA(0x00831520, 0xf6)
bool t_script_player_owns_town::write(std::streambuf& stream) const
{
	if (!t_script_player_boolean_expression::write(stream))
		return false;
	return write_string16(stream, m_town_name);
}
