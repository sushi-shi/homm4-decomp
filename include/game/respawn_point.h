// The place where a wandering army appears again some time after its defeat.
#ifndef RESPAWN_POINT_H
#define RESPAWN_POINT_H

#include <streambuf>

#include "fixed_ints.h"
#include "adv_map_point.h"
#include "creature_array.h"
#include "town_type.h"

class t_adventure_map;

class t_respawn_point
{
public:
	t_respawn_point(t_town_type alignment, i32 creature_experience, i32 growth, i32 hero_experience, bool on_water,
                 u8 patrol_radius, t_patrol_type patrol_type, t_adv_map_point location);
	t_respawn_point(std::streambuf& stream, u16 version);

	static u16 get_version();

	t_town_type get_alignment() const
	{
		return m_alignment;
	}
	i32  get_current_xp(i32 day) const;
	bool get_on_water() const
	{
		return m_on_water;
	}
	bool respawn(t_adventure_map& map);
	bool write(std::streambuf& stream) const;

private:
	t_town_type     m_alignment;
	i32             m_creature_experience; // 700 at most, and so is the sum with that of the heroes
	i32             m_growth;              // of the experience, in a day; saved, but nothing uses it
	i32             m_hero_experience;
	bool            m_on_water;
	u8   m_patrol_radius;
	t_patrol_type   m_patrol_type;
	t_adv_map_point m_location;
};

#endif
