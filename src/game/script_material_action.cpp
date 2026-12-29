#include "precompiled.h"

#include "script_material_action.h"

#include "adventure_map.h"
#include "army.h"
#include "basic_dialog.h"
#include "creature_array.h"
#include "enum_operators.h"
#include "player.h"
#include "script_context.h"
#include "script_targeting.h"
#include "streambuf_operators.h"

VA(0x0082fb90, 0x87)
bool t_script_material_action::read(std::streambuf& stream, int version)
{
	if (!t_script_targeted_action<t_script_player_target>::read(stream, version))
		return false;
	for (t_material i = k_gold; i < k_material_count; enum_incr(i))
		m_materials[i] = get<unsigned long>(stream);
	return true;
}

VA(0x0082fc20, 0x94)
bool t_script_material_action::write(std::streambuf& stream) const
{
	if (!t_script_targeted_action<t_script_player_target>::write(stream))
		return false;
	for (t_material i = k_gold; i < k_material_count; enum_incr(i))
		put<unsigned long>(stream, m_materials[i]);
	return true;
}

VA(0x0082fcc0, 0x5c)
void t_script_material_action::add_icons(t_basic_dialog*                                  dialog,
                                         t_counted_ptr<t_script_action_execution_context> execution) const
{
	dialog->add_materials(m_materials, true);
}

VA(0x0082fd20, 0xc5)
bool t_script_take_material::read_from_map(std::streambuf& stream, int version)
{
	if (!t_script_material_action::read_from_map(stream, version))
		return false;
	for (t_material i = k_gold; i < k_material_count; enum_incr(i))
		m_materials[i] = -get<unsigned long>(stream);
	return true;
}

VA(0x0082fdf0, 0xc3)
bool t_script_give_material::read_from_map(std::streambuf& stream, int version)
{
	if (!t_script_material_action::read_from_map(stream, version))
		return false;
	for (t_material i = k_gold; i < k_material_count; enum_incr(i))
		m_materials[i] = get<unsigned long>(stream);
	return true;
}

VA(0x0082fec0, 0x34)
void t_script_material_action::execute(t_script_context_hero const& context,
                                       t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_player* player = select_player_by_target(get_target(), context.adventure_map, NULL, context.player, context.other_player);

	if (player != NULL)
		player->gain(m_materials);
}

VA(0x0082ff00, 0x4f)
void t_script_material_action::execute(t_script_context_town const& context,
                                       t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_player* player = select_player_by_target(get_target(), context.adventure_map, context.object,
	                                           context.army != NULL ? context.army->get_owner() : NULL, context.other_player);

	if (player != NULL)
		player->gain(m_materials);
}

// Retail bug: the object is not handed on, so in an event of a dwelling, a windmill, a shipyard or
// a lighthouse the owner is nobody, and nobody gets the materials. An event of a town or a mine
// knows its owner. The actions and conditions for a player have the same.
VA(0x0082ff50, 0x2f)
void t_script_material_action::execute(t_script_context_object const& context,
                                       t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_player* player = select_player_by_target(get_target(), context.adventure_map, NULL, NULL, NULL);

	if (player != NULL)
		player->gain(m_materials);
}

VA(0x0082ff80, 0x34)
void t_script_material_action::execute(t_script_context_army const& context,
                                       t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_player* player = select_player_by_target(get_target(), context.adventure_map, NULL, context.player, context.other_player);

	if (player != NULL)
		player->gain(m_materials);
}

void t_script_material_action::execute(t_script_context_global const& context,
                                       t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_player* player = select_player_by_target(get_target(), context.adventure_map, NULL, NULL, NULL);

	if (player != NULL)
		player->gain(m_materials);
}
