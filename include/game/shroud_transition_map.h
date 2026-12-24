// The borders between the visible and the dark tiles of the adventure map, as one team sees them.
//
// Evidence: only what the headers and map_renderer need is described. The debug map has the names. The drawing of the shroud
// reads transitions of two bytes, with the bits of a road.
#ifndef SHROUD_TRANSITION_MAP_H
#define SHROUD_TRANSITION_MAP_H

#include <assert.h>
#include <vector>

#include "abstract_tile.h"
#include "copy_on_write_ptr.h"
#include "isometric_map.h"
#include "tile_size.h"

// What can be seen of a neighbor reaches into the tile; the mask says where.
class t_shroud_transition
{
public:
	unsigned get_id() const // of the mask in its set
	{
		return m_id;
	}
	unsigned get_mask_set() const
	{
		return m_mask_set;
	}
	t_tile_visibility get_visibility() const
	{
		return static_cast<t_tile_visibility>(m_visibility);
	}

private:
	unsigned short m_visibility : 2;
	unsigned short m_id : 9;
	unsigned short m_mask_set : 5;
};

class t_shroud_transition_map : public t_isometric_map<t_copy_on_write_ptr<std::vector<t_shroud_transition> > >
{
public:
	t_shroud_transition_map(int size, int level_count)
		: t_isometric_map<t_copy_on_write_ptr<std::vector<t_shroud_transition> > >(
			  size, 32, level_count, t_copy_on_write_ptr<std::vector<t_shroud_transition> >())
	{
	}

	std::vector<t_shroud_transition> const& get_transitions(t_level_map_point_2d const& point) const
	{
		assert(is_valid(point));
		return *get(point);
	}
	void take_transitions(t_level_map_point_2d const& point, std::vector<t_shroud_transition>& transitions)
	{
		assert(is_valid(point));
		get(point)->swap(transitions);
	}
};

#endif
