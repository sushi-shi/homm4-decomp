// What a player sees of a cell of the adventure map.
//
// Evidence: the inline functions of the debug map.
#ifndef TILE_VISIBILITY_DATA_H
#define TILE_VISIBILITY_DATA_H

#include "skill.h"

class t_tile_visibility_data
{
public:
	t_tile_visibility_data(bool is_visible)
		: m_anti_stealth(k_mastery_none), m_is_visible(is_visible)
	{
	}
	t_tile_visibility_data(t_skill_mastery anti_stealth)
		: m_anti_stealth(anti_stealth), m_is_visible(true)
	{
	}

	t_skill_mastery get_anti_stealth() const
	{
		return m_anti_stealth;
	}
	bool is_visible() const
	{
		return m_is_visible;
	}

private:
	t_skill_mastery m_anti_stealth;
	bool            m_is_visible;
}; // SIZE(t_tile_visibility_data, 0x8)

#endif
