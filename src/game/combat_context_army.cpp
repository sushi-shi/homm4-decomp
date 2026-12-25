// A combat of two armies on the adventure map.
#include "precompiled.h"
#include "combat_context_army.h"

#include "adventure_map.h"
#include "adventure_map_window.h"
#include "combat_result.h"
#include "saved_combat.h"
#include "streambuf_operators.h"
#include "va.h"

VA(0x005e94e0, 0x32)
t_combat_context_army::t_combat_context_army()
{
	m_is_restored = false;
}

VA(0x005e9620, 0xf5)
t_combat_context_army::t_combat_context_army(t_army* attacker, t_army* defender, t_adv_map_point const& origin)
	: t_combat_context_adv_object(attacker, defender, defender->get_position(), 0, 0)
{
	m_defending_army = defender;
	m_is_restored = false;
	m_origin = origin;
}

t_combat_context_type t_combat_context_army::get_type() const
{
	return k_combat_context_army;
}

// The mover of the army that has won does not exist any more in a restored combat, so that a new one brings it on its way.
VA(0x005e9720, 0x109)
void t_combat_context_army::on_combat_end(t_combat_result result)
{
	t_combat_context_adv_object::on_combat_end(result);
	if (!m_is_restored)
		return;
	if (result < k_combat_result_attacker_defeated || !defender_won(result))
		return;
	if (m_defending_army->get_position() == m_origin)
		return;

	t_adventure_map*        map = m_defender->get_map();
	t_adventure_map_window* window = map->get_map_window();

	if (window->get_object_mover() == 0)
		window->move_enemy_army(m_defending_army, m_origin);
}

VA(0x005e9830, 0xe3)
bool t_combat_context_army::read(std::streambuf& stream, t_adventure_map& map, t_saved_combat& saved_combat)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > 0)
		return false;
	if (!t_combat_context_adv_object::read(stream, map, saved_combat))
		return false;
	::read(stream, &m_origin, sizeof(m_origin));
	if (!saved_combat.is_remote())
		m_defending_army = dynamic_cast<t_army*>(m_defender);
	m_is_restored = true;
	return true;
}

VA(0x005e9920, 0x6c)
bool t_combat_context_army::write(std::streambuf& stream) const
{
	put<unsigned short>(stream, 0);
	if (!t_combat_context_adv_object::write(stream))
		return false;
	::write(stream, &m_origin, sizeof(m_origin));
	return true;
}
