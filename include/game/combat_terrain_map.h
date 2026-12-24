// What hinders an object of a certain size in the cells of the battlefield.
//
// Evidence: partial. set_points (0x006255F0) uses the last two members.
#ifndef COMBAT_TERRAIN_MAP_H
#define COMBAT_TERRAIN_MAP_H

#include "isometric_map.h"

class t_battlefield;
class t_combat_creature;
struct t_map_rect_2d;

class t_combat_terrain_map : public t_isometric_map<unsigned long>
{
public:
	t_combat_terrain_map(int footprint_size, t_battlefield& battlefield);

	void refresh(t_combat_creature const* creature);
	void refresh(t_map_rect_2d const& rect, t_combat_creature const* creature);

protected:
	void set_points(t_map_rect_2d const& rect, t_combat_creature const* creature);

	int            m_footprint_size;
	t_battlefield* m_battlefield;
};

#endif
