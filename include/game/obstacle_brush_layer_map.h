// The layer of an obstacle brush that each tile of the adventure map belongs to. The campaign
// editor makes such a map from what is selected, and the renderers of the maps show each layer in
// a color of its own. In the game nobody sets one.
//
// Evidence: new in Complete; the debug build does not have it. The type information of the campaign
// editor has the name of the class and shows that t_counted_object is its only base, so the map is
// a member. The other names are proposals.
#ifndef OBSTACLE_BRUSH_LAYER_MAP_H
#define OBSTACLE_BRUSH_LAYER_MAP_H

#include "counted_object.h"
#include "isometric_map.h"
#include "map_point_2d.h"
#include "vector_set.h"

// A negative number stands for no layer.
class t_obstacle_brush_layer_map : public t_counted_object
{
public:
	t_isometric_map<int> const& get_layers() const
	{
		return m_layers;
	}
	int get_max_layer() const
	{
		return m_max_layer;
	}

private:
	t_isometric_map<int> m_layers;
	int                  m_max_layer;
}; // SIZE(t_obstacle_brush_layer_map, 0x38)

// The tiles on which the two maps do not agree, on whatever level.
t_vector_set<t_map_point_2d> get_differing_points(t_isometric_map<int> const& left, t_isometric_map<int> const& right);

#endif
