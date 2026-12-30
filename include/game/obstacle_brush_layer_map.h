// The layer of an obstacle brush that each tile of the adventure map belongs to. The campaign
// editor makes such a map from what is selected, and the renderers of the maps show each layer in
// a color of its own. In the game nobody sets one.
//
// Evidence: new in Complete; the debug build does not have it. The type information of the campaign
// editor has the name of the class and shows that t_counted_object is its only base, so the map is
// a member. Its function at 0x609d00 makes one and has the code of the constructor and of set_layer
// in it, so what they do is proven, but not where one ends. The other names are proposals.
// The k_pi between the colors of the layers and the table of obstacle_type is this unit's: in the
// games up to 2.2, which lack the unit, obstacle_type has none in front of its table.
#ifndef OBSTACLE_BRUSH_LAYER_MAP_H
#define OBSTACLE_BRUSH_LAYER_MAP_H

#include "counted_object.h"
#include "isometric_map.h"
#include "map_point_2d.h"
#include "vector_set.h"

class t_obstacle_brush_layer_map : public t_counted_object
{
public:
	// The layer of a tile that the brush does not cover. The name is ours.
	enum
	{
		k_no_layer = -1
	};

	// Dead in retail (never called): only the campaign editor makes one. No tile has a layer yet.
	t_obstacle_brush_layer_map(int size, int levels, int max_layer)
		: m_layers(size, levels, 1, k_no_layer), m_max_layer(max_layer)
	{
	}

	t_isometric_map<int> const& get_layers() const
	{
		return m_layers;
	}
	int get_max_layer() const
	{
		return m_max_layer;
	}
	// Dead in retail (never called): only the campaign editor calls it.
	void set_layer(t_level_map_point_2d const& point, int layer)
	{
		m_layers.get(point) = layer;
	}

private:
	t_isometric_map<int> m_layers;
	int                  m_max_layer;
}; // SIZE(t_obstacle_brush_layer_map, 0x38)

// The tiles on which the two maps do not agree, on whatever level.
t_vector_set<t_map_point_2d> get_differing_points(t_isometric_map<int> const& left, t_isometric_map<int> const& right);

#endif
