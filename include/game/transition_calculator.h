// Finds which terrains and roads reach into a tile from its neighbors.
//
// Evidence: partial, for the maps of a combat. The debug build has the adapter and set_transitions; do_set_transitions is
// 0x008C24D0.
#ifndef TRANSITION_CALCULATOR_H
#define TRANSITION_CALCULATOR_H

#include "adv_map_point.h"
#include "owned_ptr.h"
#include "screen_point.h"

class t_abstract_tile;

namespace transition_calculator_details
{

// What the calculator has to know of a map.
class t_abstract_terrain_map
{
public:
	virtual int                    get_row_end(int row) const = 0;
	virtual int                    get_row_start(int row) const = 0;
	virtual int                    get_size() const = 0;
	virtual t_abstract_tile const& get_tile(t_level_map_point_2d const& point) const = 0;
	virtual t_abstract_tile&       get_tile(t_level_map_point_2d const& point) = 0;
	virtual t_screen_point         get_view_size() const = 0;
	virtual bool                   is_valid(t_level_map_point_2d const& point) const = 0;
	virtual bool                   is_valid(t_map_point_2d const& point) const = 0;

protected:
	~t_abstract_terrain_map()
	{
	}
};

template <class t_map>
class t_terrain_map_adapter : public t_abstract_terrain_map
{
public:
	t_terrain_map_adapter(t_map& map)
		: m_map(map)
	{
	}

	virtual int get_row_end(int row) const
	{
		return m_map.get_row_end(row);
	}
	virtual int get_row_start(int row) const
	{
		return m_map.get_row_start(row);
	}
	virtual int get_size() const
	{
		return m_map.get_size();
	}
	virtual t_abstract_tile const& get_tile(t_level_map_point_2d const& point) const
	{
		return const_cast<t_map const&>(m_map).get_tile(point);
	}
	virtual t_abstract_tile& get_tile(t_level_map_point_2d const& point)
	{
		return m_map.get_tile(point);
	}
	virtual t_screen_point get_view_size() const
	{
		return m_map.get_view_size();
	}
	virtual bool is_valid(t_level_map_point_2d const& point) const
	{
		return m_map.is_valid(point);
	}
	virtual bool is_valid(t_map_point_2d const& point) const
	{
		return m_map.is_valid(point);
	}

protected:
	t_map& m_map;
};

} // namespace transition_calculator_details

class t_transition_calculator
{
public:
	t_transition_calculator();
	~t_transition_calculator();

	// Returns whether something has changed.
	template <class t_map>
	bool set_transitions(t_map& map, t_level_map_point_2d const& point)
	{
		transition_calculator_details::t_terrain_map_adapter<t_map> adapter(map);

		return do_set_transitions(adapter, point);
	}

private:
	class t_impl;

	bool do_set_transitions(transition_calculator_details::t_abstract_terrain_map& map, t_level_map_point_2d const& point);

	t_owned_ptr<t_impl> m_impl;
};

#endif
