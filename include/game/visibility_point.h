// A tile whose visibility for a team has changed, with what the team saw of it before.
#ifndef VISIBILITY_POINT_H
#define VISIBILITY_POINT_H

#include <cassert>

#include "abstract_tile.h"
#include "map_point_2d.h"
#include "skill_type.h"

class t_visibility_point : public t_map_point_2d
{
public:
	t_visibility_point(t_map_point_2d const& point, t_tile_visibility visibility, t_skill_mastery anti_stealth)
		: t_map_point_2d(point), m_visibility(visibility), m_anti_stealth(anti_stealth)
	{
		assert(visibility >= 0 && visibility < k_tile_visibility_count);
		assert(anti_stealth >= k_mastery_none && anti_stealth < k_skill_mastery_count);
	}

	t_skill_mastery get_anti_stealth() const
	{
		return static_cast<t_skill_mastery>(m_anti_stealth);
	}
	t_tile_visibility get_visibility() const
	{
		return static_cast<t_tile_visibility>(m_visibility);
	}

private:
	short m_visibility;
	short m_anti_stealth;
}; // SIZE(t_visibility_point, 0xc)

#endif
