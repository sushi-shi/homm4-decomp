// The ground of a battlefield: its tiles, and the corners of the tiles with their
// heights and their light.
#ifndef BATTLEFIELD_TERRAIN_MAP_H
#define BATTLEFIELD_TERRAIN_MAP_H

#include <streambuf>

#include "abstract_tile.h"
#include "counted_object.h"
#include "map_point_2d.h"
#include "owned_ptr.h"
#include "quad.h"
#include "screen_point.h"
#include "terrain_subtype.h"

class t_metatile_map;

class t_battlefield_terrain_tile : public t_abstract_tile
{
public:
	t_battlefield_terrain_tile()
	{
		set_terrain(k_terrain_grass);
		set_terrain_subtype(k_grass_dry);
	}
};

class t_battlefield_terrain_tile_vertex : public t_abstract_tile_vertex
{
};

class t_battlefield_terrain_map : public t_counted_object
{
public:
	t_battlefield_terrain_map();
	t_battlefield_terrain_map(t_battlefield_terrain_map const& other);
	virtual ~t_battlefield_terrain_map();
	t_battlefield_terrain_map& operator=(t_battlefield_terrain_map const& other);

	static t_screen_point get_view_size();

	// Finds the transitions between the terrains and roads again.
	void                                             establish_transitions();
	t_metatile_map const&                            get_metatile_map() const;
	t_screen_point                                   get_screen_point(t_map_point_2d const& point) const;
	int                                              get_size() const;
	t_battlefield_terrain_tile&                      get_tile(t_map_point_2d const& point);
	t_battlefield_terrain_tile const&                get_tile(t_map_point_2d const& point) const;
	int                                              get_tile_row_end(int row) const;
	int                                              get_tile_row_start(int row) const;
	t_battlefield_terrain_tile_vertex&               get_tile_vertex(t_map_point_2d const& point);
	t_battlefield_terrain_tile_vertex const&         get_tile_vertex(t_map_point_2d const& point) const;
	t_quad<t_battlefield_terrain_tile_vertex&>       get_tile_vertex_quad(t_map_point_2d const& point);
	t_quad<t_battlefield_terrain_tile_vertex const&> get_tile_vertex_quad(t_map_point_2d const& point) const;
	int                                              get_tile_vertex_row_end(int row) const;
	int                                              get_tile_vertex_row_start(int row) const;
	int                                              get_vertex_size() const;
	bool                                             is_valid(t_map_point_2d const& point) const;
	bool                                             read(std::streambuf& stream);
	void                                             recalculate_vertex_lighting();
	// The corners around may differ in height only a little, so they are moved too.
	void                                             reset_height(t_map_point_2d const& point, int height);
	void                                             set_river_height();
	bool                                             write(std::streambuf& stream) const;

private:
	class t_impl;

	t_owned_ptr<t_impl> m_impl;
}; // SIZE(t_battlefield_terrain_map, 0xc)

#endif
