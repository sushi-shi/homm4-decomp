// The place where a wandering army appears again some time after its defeat.
//
// Evidence: the constructor (0x00802ce0) fills all the members.
#ifndef RESPAWN_POINT_H
#define RESPAWN_POINT_H

#include <streambuf>

#include "adv_map_point.h"
#include "creature_array.h"
#include "town_type.h"

class t_adventure_map;

class t_respawn_point
{
public:
	t_respawn_point(t_town_type alignment, int creature_experience, int growth, int hero_experience, bool on_water,
	                unsigned char patrol_radius, t_patrol_type patrol_type, t_adv_map_point location);
	t_respawn_point(std::streambuf& stream, unsigned short version);

	static unsigned short get_version();

	t_town_type get_alignment() const
	{
		return m_alignment;
	}
	int  get_current_xp(int day) const;
	bool get_on_water() const
	{
		return m_on_water;
	}
	bool respawn(t_adventure_map& map);
	bool write(std::streambuf& stream) const;

private:
	t_town_type     m_alignment;
	int             m_creature_experience; // 700 at most, and so is the sum with that of the heroes
	int             m_growth;              // of the experience, in a day; saved, but nothing uses it
	int             m_hero_experience;
	bool            m_on_water;
	unsigned char   m_patrol_radius;
	t_patrol_type   m_patrol_type;
	t_adv_map_point m_location;
}; // SIZE(t_respawn_point, 0x28)

#endif
