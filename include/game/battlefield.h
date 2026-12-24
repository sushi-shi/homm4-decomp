// The place where a combat happens, with everything that stands on it.
//
// Evidence: partial, only what other units ask for. t_creature_stack gets the flag 0x36c as the argument `at_sea`,
// check_steal_enchantment (0x005B26C0) walks over the list 0xd0.
#ifndef BATTLEFIELD_H
#define BATTLEFIELD_H

#include "battlefield_size.h"
#include "combat_creature_list.h"

class t_combat_creature;
class t_combat_object_base;

struct t_map_point_2d;

class t_battlefield
{
public:
	bool can_place(t_combat_object_base const& object, t_map_point_2d const& position) const;
	bool can_see(t_combat_creature const& creature, t_combat_creature const& target) const;
	bool can_see_cell(t_combat_creature const& creature, t_map_point_2d const& position) const;

	t_combat_creature_list::iterator creatures_begin()
	{
		return m_creatures.begin();
	}
	t_combat_creature_list::iterator creatures_end()
	{
		return m_creatures.end();
	}
	bool is_sea_battle() const
	{
		return m_is_sea_battle;
	}

private:
	unsigned char          m_unknown_000[0xd0];
	t_combat_creature_list m_creatures;
	unsigned char          m_unknown_0dc[0x36c - 0xdc];
	bool                   m_is_sea_battle;
};

#endif
