// The layer of an obstacle brush that each tile of the adventure map belongs to. The campaign
// editor makes such a map from what is selected, and the renderers of the maps show each layer in
// a color of its own. In the game nobody sets one.
#ifndef OBSTACLE_BRUSH_LAYER_MAP_H
#define OBSTACLE_BRUSH_LAYER_MAP_H

#include "fixed_ints.h"
#include "counted_object.h"
#include "isometric_map.h"
#include "map_point_2d.h"
#include "vector_set.h"

class t_obstacle_brush_layer_map : public t_counted_object
{
public:
	// The layer of a tile that the brush does not cover.
	enum
	{
		k_no_layer = -1
	};

	// Never called: only the campaign editor makes one. No tile has a layer yet.
	t_obstacle_brush_layer_map(i32 size, i32 levels, i32 max_layer)
		: m_layers(size, levels, 1, k_no_layer), m_max_layer(max_layer)
	{
	}

	t_isometric_map<i32> const& get_layers() const
	{
		return m_layers;
	}
	i32 get_max_layer() const
	{
		return m_max_layer;
	}
	// Never called: only the campaign editor calls it.
	void set_layer(t_level_map_point_2d const& point, i32 layer)
	{
		m_layers.get(point) = layer;
	}

private:
	t_isometric_map<i32> m_layers;
	i32                  m_max_layer;
};

// The tiles on which the two maps do not agree, on whatever level.
t_vector_set<t_map_point_2d> get_differing_points(t_isometric_map<i32> const& left, t_isometric_map<i32> const& right);

#endif
