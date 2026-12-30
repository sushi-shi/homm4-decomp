#include "precompiled.h"

#include "script_material_quantity.h"

#include "abstract_script_action.h"
#include "creature_array.h"
#include "player.h"
#include "script_context.h"
#include "script_targeting.h"
#include "streambuf_operators.h"
#include "town.h"

bool t_script_material_quantity::read_from_map(std::streambuf& stream, i32 version)
{
	if (!t_script_targeted_numeric_expression<t_script_player_target>::read_from_map(stream, version))
		return false;
	m_material = static_cast<t_material>(get<u8>(stream));
	return m_material >= 0 && m_material < k_material_count;
}

bool t_script_material_quantity::read(std::streambuf& stream, i32 version)
{
	if (!t_script_targeted_numeric_expression<t_script_player_target>::read(stream, version))
		return false;
	if (version < k_script_version_with_material)
		m_material = k_gold;
	else
		m_material = get<t_material>(stream);
	return m_material >= 0 && m_material < k_material_count;
}

bool t_script_material_quantity::write(std::streambuf& stream) const
{
	if (!t_script_targeted_numeric_expression<t_script_player_target>::write(stream))
		return false;
	put(stream, m_material);
	return true;
}

i32 t_script_material_quantity::evaluate(t_expression_context_hero const& context) const
{
	t_player const* player = select_player_by_target(get_target(), context.adventure_map, NULL, context.player, context.other_player);

	return player != NULL ? player->get_funds()[get_material()] : 0;
}

i32 t_script_material_quantity::evaluate(t_expression_context_town const& context) const
{
	t_player const* player = select_player_by_target(get_target(), context.adventure_map, context.object,
                                                  context.army != NULL ? context.army->get_owner() : NULL, context.other_player);

	return player != NULL ? player->get_funds()[get_material()] : 0;
}

i32 t_script_material_quantity::evaluate(t_expression_context_object const& context) const
{
#if HOMM4_FIX_BUGS
	t_player const* player = select_player_by_target(get_target(), context.adventure_map, context.object, 0, 0);
#else
	t_player const* player = select_player_by_target(get_target(), context.adventure_map, NULL, NULL, NULL);
#endif

	return player != NULL ? player->get_funds()[get_material()] : 0;
}

i32 t_script_material_quantity::evaluate(t_expression_context_army const& context) const
{
	t_player const* player = select_player_by_target(get_target(), context.adventure_map, NULL, context.player, context.other_player);

	return player != NULL ? player->get_funds()[get_material()] : 0;
}

i32 t_script_material_quantity::evaluate(t_expression_context_global const& context) const
{
	t_player const* player = select_player_by_target(get_target(), context.adventure_map, NULL, NULL, NULL);

	return player != NULL ? player->get_funds()[get_material()] : 0;
}
