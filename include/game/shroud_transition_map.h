// The borders between the visible and the dark tiles of the adventure map, as one team sees them.
//
// Evidence: the debug map has the names. The drawing of the shroud reads transitions of two bytes,
// with the bits of a road.
#ifndef SHROUD_TRANSITION_MAP_H
#define SHROUD_TRANSITION_MAP_H

#include <assert.h>
#include <vector>

#include "abstract_tile.h"
#include "copy_on_write_ptr.h"
#include "isometric_map.h"
#include "tile_size.h"
#include "uncopyable.h"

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
	void set_id(unsigned id)
	{
		m_id = id;
	}
	void set_mask_set(unsigned mask_set)
	{
		m_mask_set = mask_set;
	}
	void set_visibility(t_tile_visibility new_visibility)
	{
		assert(new_visibility >= 0 && new_visibility < k_tile_visibility_count);
		m_visibility = new_visibility;
	}

private:
	//       15      11 10               2 1       0
	//      +----------+------------------+---------+
	//      | mask set |   id of a mask   | visible |
	//      +----------+------------------+---------+
	//
	// The set is 5 to 9 if the team sees more of the neighbor than of the tile, else 0 to 4.
	unsigned short m_visibility : 2;
	unsigned short m_id : 9;
	unsigned short m_mask_set : 5;
}; // SIZE(t_shroud_transition, 0x2)

class t_shroud_transition_map : private t_uncopyable
{
public:
	t_shroud_transition_map(int size, int level_count)
		: m_impl(size, level_count, k_adventure_tile_height, t_copy_on_write_ptr<std::vector<t_shroud_transition> >())
	{
	}

	std::vector<t_shroud_transition> const& get_transitions(t_level_map_point_2d const& point) const
	{
		assert(m_impl.is_valid(point));
		return *m_impl.get(point);
	}
	// The vector stays empty.
	void take_transitions(t_level_map_point_2d const& point, std::vector<t_shroud_transition>& transitions)
	{
		assert(m_impl.is_valid(point));

		t_copy_on_write_ptr<std::vector<t_shroud_transition> > new_transitions;

		if (!transitions.empty())
			new_transitions->swap(transitions);
		m_impl.get(point) = new_transitions;
	}

private:
	t_isometric_map<t_copy_on_write_ptr<std::vector<t_shroud_transition> > > m_impl;
}; // SIZE(t_shroud_transition_map, 0x2c)

#endif
