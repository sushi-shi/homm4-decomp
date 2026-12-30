// Draws the small picture of the adventure map: each point has the color of the terrain or of the
// owner of the object there.
//
// The map stands on a corner, as in the big view. Its four corners have no tiles, and the picture
// shows what lies between them:
//
//          /\
//         /  \       rows go down to the left,
//        +----+      columns down to the right
//       /|    |\
//      / |    | \
//      \ |    | /
//       \|    |/
//        +----+
//         \  /
//          \/
//
#include "precompiled.h"

#include "mini_map_renderer.h"

#include <assert.h>

#include <algorithm>
#include <map>

#include "abstract_adv_object.h"
#include "abstract_adventure_map.h"
#include "clip_list.h"
#include "convert_16_bit.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "draw_adventure_tile.h"
#include "enum_operators.h"
#include "footprint.h"
#include "map_level.h"
#include "obstacle_brush_layer_colors.h"
#include "obstacle_brush_layer_map.h"
#include "player_color.h"
#include "shroud_transition_map.h"
#include "terrain.h"

namespace mini_map_renderer_details
{
	// What all renderers of one map share.
	//
	// Evidence: for all asserts of this file the debug build proves the place and the
	// length, the wording is ours.
	class t_internal_map_data : public t_counted_object
	{
	public:
		t_internal_map_data(t_abstract_adventure_map const& adventure_map);

		void add_renderer(t_mini_map_renderer* renderer, t_counted_ptr<t_obstacle_brush_layer_map>& layer_map);
		int  remove_renderer(t_mini_map_renderer* renderer);

		void clear_obstacle_brush_layer_map();
		void on_adv_object_moved(int object_id);
		void on_adv_object_placed(int object_id);
		void on_moving_adv_object(int object_id);
		void on_removing_adv_object(int object_id);
		void on_terrain_changed(int level, t_vector_set<t_map_point_2d> const& points);
		void on_visibility_changed(int team, int level, t_vector_set<t_map_point_2d> const& points);
		void refresh();
		void set_obstacle_brush_layer_map(t_obstacle_brush_layer_map const& layer_map);

	private:
		t_abstract_adventure_map const&           m_map;
		t_vector_set<t_mini_map_renderer*>        m_renderers;
		t_counted_ptr<t_obstacle_brush_layer_map> m_obstacle_brush_layer_map; // the game makes none, it stays NULL
	}; // SIZE(t_internal_map_data, 0x20)

	void t_internal_map_data::add_renderer(t_mini_map_renderer*                       renderer,
	                                       t_counted_ptr<t_obstacle_brush_layer_map>& layer_map)
	{
		layer_map = m_obstacle_brush_layer_map;
		assert(m_renderers.find(renderer) == m_renderers.end());
		m_renderers.insert(renderer);
	}

	int t_internal_map_data::remove_renderer(t_mini_map_renderer* renderer)
	{
		assert(m_renderers.find(renderer) != m_renderers.end());
		m_renderers.erase(renderer);
		return m_renderers.size();
	}
}

using namespace mini_map_renderer_details;

namespace
{
	class t_map_data_map : public t_counted_object,
	                       public std::map<t_abstract_adventure_map const*, t_counted_ptr<t_internal_map_data> >
	{
	}; // SIZE(t_map_data_map, 0x18)

	VA(0x0079eb40, 0x12d)
	inline t_counted_ptr<t_map_data_map> get_map_data_map_ptr()
	{
		DATA_AT(0x00ad3e14)
		static t_counted_ptr<t_map_data_map> map_data_map_ptr(new t_map_data_map);

		return map_data_map_ptr;
	}

	VA(0x0079eab0, 0x86)
	t_internal_map_data* get_map_data_ptr(t_abstract_adventure_map const& adventure_map)
	{
		t_map_data_map const&          map_data_map = *get_map_data_map_ptr();
		t_map_data_map::const_iterator map_data = map_data_map.find(&adventure_map);

		t_internal_map_data* result;

		if (map_data != map_data_map.end())
			result = map_data->second.get();
		else
			result = NULL;
		return result;
	}

	// The colors of each terrain: one, or two for the two kinds of ground.
	VA(0x0079edd0, 0x4c3)
	t_pixel_24 const* const (&get_terrain_color_source_table())[k_terrain_count]
	{
		static t_pixel_24 const k_water_color_table[] = {t_pixel_24(0x53, 0x85, 0xb7), t_pixel_24(0x41, 0x68, 0x8f)};
		static t_pixel_24 const k_grass_color_table[] = {t_pixel_24(0x44, 0x60, 0x13), t_pixel_24(0x2c, 0x67, 0x0f)};
		static t_pixel_24 const k_rough_color_table[] = {t_pixel_24(0x7a, 0x79, 0x63), t_pixel_24(0xb0, 0xaf, 0x90)};
		static t_pixel_24 const k_swamp_color_table[] = {t_pixel_24(0x3e, 0x41, 0x25), t_pixel_24(0x6b, 0x70, 0x40)};
		static t_pixel_24 const k_lava_color_table[] = {t_pixel_24(0x83, 0x1a, 0x0d), t_pixel_24(0x35, 0x21, 0x2f)};
		static t_pixel_24 const k_snow_color_table[] = {t_pixel_24(0xe9, 0xec, 0xf5), t_pixel_24(0xbe, 0xcb, 0xf1)};
		static t_pixel_24 const k_sand_color_table[] = {t_pixel_24(0xde, 0xd2, 0x91), t_pixel_24(0xfc, 0xce, 0x60)};
		static t_pixel_24 const k_dirt_color_table[] = {t_pixel_24(0x70, 0x58, 0x40), t_pixel_24(0x58, 0x4c, 0x30)};
		static t_pixel_24 const k_subterranean_color_table[] = {t_pixel_24(0xa5, 0x9c, 0x6b), t_pixel_24(0xd8, 0xd1, 0xb6)};
		static t_pixel_24 const k_water_river_color_table[] = {t_pixel_24(0x53, 0x85, 0xb7)};
		static t_pixel_24 const k_lava_river_color_table[] = {t_pixel_24(0xdf, 0x2f, 0x00)};
		static t_pixel_24 const k_ice_river_color_table[] = {t_pixel_24(0xbe, 0xcb, 0xf1)};
		static t_pixel_24 const k_magic_all_color_table[] = {t_pixel_24(0x69, 0x6b, 0x79)};
		static t_pixel_24 const k_magic_life_color_table[] = {t_pixel_24(0xba, 0x7f, 0xd3)};
		static t_pixel_24 const k_magic_order_color_table[] = {t_pixel_24(0x68, 0x53, 0xd3)};
		static t_pixel_24 const k_magic_death_color_table[] = {t_pixel_24(0x1f, 0x1e, 0x2d)};
		static t_pixel_24 const k_magic_chaos_color_table[] = {t_pixel_24(0x9b, 0x26, 0x26)};
		static t_pixel_24 const k_magic_nature_color_table[] = {t_pixel_24(0x3e, 0xc5, 0x50)};
		static t_pixel_24 const k_might_color_table[] = {t_pixel_24(0x90, 0x40, 0x0f)};

		static t_pixel_24 const* const color_table[k_terrain_count] =
		{
			k_water_color_table,
			k_grass_color_table,
			k_rough_color_table,
			k_swamp_color_table,
			k_lava_color_table,
			k_snow_color_table,
			k_sand_color_table,
			k_dirt_color_table,
			k_subterranean_color_table,
			k_water_river_color_table,
			k_lava_river_color_table,
			k_ice_river_color_table,
			k_magic_all_color_table,
			k_magic_life_color_table,
			k_magic_order_color_table,
			k_magic_death_color_table,
			k_magic_chaos_color_table,
			k_magic_nature_color_table,
			k_might_color_table
		};

		return color_table;
	}

	// Keeps the colors of the terrains in the layout of the screen.
	class t_terrain_color_table_maintainer : private t_pixel_mask_viewer
	{
	public:
		t_terrain_color_table_maintainer(unsigned short* (&color_table)[k_terrain_count]);

	private:
		void         build_color_table();
		virtual void on_pixel_masks_changed();

		unsigned short* (&m_color_table)[k_terrain_count];
	};

	VA(0x0079f3d0, 0xc4)
	t_terrain_color_table_maintainer::t_terrain_color_table_maintainer(unsigned short* (&color_table)[k_terrain_count])
		: m_color_table(color_table)
	{
		build_color_table();
	}

	void t_terrain_color_table_maintainer::build_color_table()
	{
		static t_pixel_24 const* const (&k_source_table)[k_terrain_count] = get_terrain_color_source_table();
		t_terrain_type terrain;

		for (terrain = k_terrain_water; terrain < k_terrain_count; enum_incr(terrain))
		{
			int subtype;
			int subtype_count = get_terrain_subtype_count(terrain);

			for (subtype = 0; subtype < subtype_count; subtype++)
				m_color_table[terrain][subtype] = convert_to_16_bit(k_source_table[terrain][subtype]);
		}
	}

	VA(0x0079f4a0, 0xaf)
	void t_terrain_color_table_maintainer::on_pixel_masks_changed()
	{
		build_color_table();
	}

	t_pixel_24 const (&get_player_color_source_table())[k_player_color_count]
	{
		static t_pixel_24 const k_color_table[k_player_color_count] =
		{
			t_pixel_24(0xe6, 0x3c, 0x3c),
			t_pixel_24(0x16, 0x33, 0xe0),
			t_pixel_24(0x14, 0xa0, 0x14),
			t_pixel_24(0xf8, 0x9d, 0x0d),
			t_pixel_24(0xd2, 0x46, 0xd2),
			t_pixel_24(0x46, 0xdc, 0xdc),
			t_pixel_24(0xa0, 0xa0, 0xa0)
		};

		return k_color_table;
	}

	// Keeps the colors of the players in the layout of the screen.
	class t_player_color_table_maintainer : private t_pixel_mask_viewer
	{
	public:
		t_player_color_table_maintainer(unsigned short (&color_table)[k_player_color_count]);

	private:
		void         build_color_table();
		virtual void on_pixel_masks_changed();

		unsigned short (&m_color_table)[k_player_color_count];
	};

	VA(0x0079f560, 0x193)
	t_player_color_table_maintainer::t_player_color_table_maintainer(unsigned short (&color_table)[k_player_color_count])
		: m_color_table(color_table)
	{
		build_color_table();
	}

	void t_player_color_table_maintainer::build_color_table()
	{
		static t_pixel_24 const (&color_source_table)[k_player_color_count] = get_player_color_source_table();
		t_player_color color;

		for (color = k_player_red; color < k_player_color_count; enum_incr(color))
			m_color_table[color] = convert_to_16_bit(color_source_table[color]);
	}

	VA(0x0079f710, 0x153)
	void t_player_color_table_maintainer::on_pixel_masks_changed()
	{
		build_color_table();
	}

	inline unsigned short get_terrain_color(t_terrain_type type, int subtype)
	{
		assert(type >= 0 && type < k_terrain_count);
		assert(subtype >= 0 && subtype < get_terrain_subtype_count(type));

		static unsigned short water_color_table[2];
		static unsigned short grass_color_table[2];
		static unsigned short rough_color_table[2];
		static unsigned short swamp_color_table[2];
		static unsigned short lava_color_table[2];
		static unsigned short snow_color_table[2];
		static unsigned short sand_color_table[2];
		static unsigned short dirt_color_table[2];
		static unsigned short subterranean_color_table[2];
		static unsigned short water_river_color_table[1];
		static unsigned short lava_river_color_table[1];
		static unsigned short ice_river_color_table[1];
		static unsigned short magic_all_color_table[1];
		static unsigned short magic_life_color_table[1];
		static unsigned short magic_order_color_table[1];
		static unsigned short magic_death_color_table[1];
		static unsigned short magic_chaos_color_table[1];
		static unsigned short magic_nature_color_table[1];
		static unsigned short might_color_table[1];

		DATA_AT(0x00a73c08)
		static unsigned short* color_table[k_terrain_count] =
		{
			water_color_table,
			grass_color_table,
			rough_color_table,
			swamp_color_table,
			lava_color_table,
			snow_color_table,
			sand_color_table,
			dirt_color_table,
			subterranean_color_table,
			water_river_color_table,
			lava_river_color_table,
			ice_river_color_table,
			magic_all_color_table,
			magic_life_color_table,
			magic_order_color_table,
			magic_death_color_table,
			magic_chaos_color_table,
			magic_nature_color_table,
			might_color_table
		};
		static t_terrain_color_table_maintainer const k_maintainer(color_table);

		return color_table[type][subtype];
	}

	inline unsigned short get_player_color(t_player_color color)
	{
		assert(color >= 0 && color < k_player_color_count);

		DATA_AT(0x00ad3dc0)
		static unsigned short                        color_table[k_player_color_count];
		static t_player_color_table_maintainer const k_maintainer(color_table);

		return color_table[color];
	}

	// An object that can have an owner hides the ground, with the color of the owner or
	// with gray if it has none. Under decorative objects, such as trees and mountains, the
	// ground is a quarter darker.
	VA(0x0079f870, 0x1a1)
	unsigned short get_terrain_color(t_abstract_adventure_map const& adventure_map, t_map_point_2d const& point,
	                                 t_abstract_adventure_tile const& tile, int team)
	{
		bool is_blocked = false;
		int  count = tile.get_intersecting_object_count();
		int  i;

		for (i = 0; i < count; i++)
		{
			int                          object_id = tile.get_intersecting_object_id(i);
			t_abstract_adv_object const& object = adventure_map.get_object(object_id);

			if (team >= 0 && !object.is_visible_to(team))
				continue;

			t_player_color color = object.get_player_color();

			if (color != k_player_none)
				return get_player_color(color);
			if (!is_blocked && object.is_decorative())
			{
				t_level_map_point_2d const& object_pos = adventure_map.get_object_pos(object_id);

				if (object.get_footprint().is_cell_impassable(point - object_pos))
					is_blocked = true;
			}
		}

		unsigned short color = get_terrain_color(tile.get_terrain(), tile.get_terrain_subtype());

		if (is_blocked)
			color -= alpha_4(color);
		return color;
	}

	// A frame, one point wide.
	VA(0x0079fa40, 0x253)
	void draw_rect(t_screen_rect const& rect, t_abstract_bitmap<unsigned short>& bitmap, unsigned short color,
	               t_screen_rect const& clip)
	{
		if (!is_normalized(rect))
			return;
		if (rect.width() <= 2 || rect.height() <= 2)
		{
			if (intersect(rect, clip))
				fill(bitmap, intersection(rect, clip), color);
		}
		else
		{
			t_screen_rect side(rect.left, rect.top, rect.right, rect.top + 1);

			if (intersect(side, clip))
				fill(bitmap, intersection(side, clip), color);
			side.top = rect.bottom - 1;
			side.bottom = rect.bottom;
			if (intersect(side, clip))
				fill(bitmap, intersection(side, clip), color);
			side.top = rect.top + 1;
			side.bottom = rect.bottom - 1;
			side.left = rect.left;
			side.right = rect.left + 1;
			if (intersect(side, clip))
				fill(bitmap, intersection(side, clip), color);
			side.left = rect.right - 1;
			side.right = rect.right;
			if (intersect(side, clip))
				fill(bitmap, intersection(side, clip), color);
		}
	}

	inline unsigned short get_lit_terrain_color(t_abstract_adventure_map const& adventure_map, t_level_map_point_2d const& point,
	                                            t_abstract_adventure_tile const& tile, int team, bool is_odd_column,
	                                            bool is_odd_row)
	{
		unsigned short color;

		if (tile.get_rock_terrain_type() == k_rock_none)
		{
			color = get_terrain_color(adventure_map, point, tile, team);
			color = apply_lighting(color, adventure_map.get_tile_vertex(point).get_light(), is_odd_column, is_odd_row);
		}
		else
			color = k_black;
		return color;
	}

	bool transitions_to_unexplored(t_shroud_transition_map const& shroud_transition_map, t_level_map_point_2d const& point)
	{
		std::vector<t_shroud_transition> const&          transitions = shroud_transition_map.get_transitions(point);
		std::vector<t_shroud_transition>::const_iterator stop = transitions.end();
		std::vector<t_shroud_transition>::const_iterator iterator = transitions.begin();

		for (; iterator != stop; ++iterator)
			if (iterator->get_visibility() == k_tile_unexplored)
				return true;
		return false;
	}

	// The border of the unexplored area is darker, and so is what shines through on its other side.
	VA(0x0079fca0, 0x234)
	unsigned short get_color(t_abstract_adventure_map const& adventure_map, t_shroud_transition_map const* shroud_transition_map,
	                         t_obstacle_brush_layer_map const* layer_map, std::vector<unsigned short> const& tile_colors,
	                         int team, t_level_map_point_2d const& point, bool is_odd_column, bool is_odd_row)
	{
		// Dead in retail (never reached): only the campaign editor shows an obstacle brush.
		if (layer_map != NULL)
		{
			int color = layer_map->get_layers().get(point);

			if (color >= 0)
				return tile_colors[color];
		}

		t_abstract_adventure_tile const& tile = adventure_map.get_tile(point);
		unsigned short                   color;

		if (team < 0 || tile.get_visibility(team) != k_tile_unexplored)
		{
			color = get_lit_terrain_color(adventure_map, point, tile, team, is_odd_column, is_odd_row);
			if (shroud_transition_map != NULL && transitions_to_unexplored(*shroud_transition_map, point))
				color = alpha_blend16(color, k_black, 5);
		}
		else
		{
			color = k_black;
			if (shroud_transition_map != NULL && !shroud_transition_map->get_transitions(point).empty())
				color = alpha_blend16(
				    color, get_lit_terrain_color(adventure_map, point, tile, team, is_odd_column, is_odd_row), 5);
		}
		return color;
	}

	// The frame around the visible part: one point outside of it, and two points wide.
	VA(0x0079fee0, 0x235)
	void invalidate_viewport_rect(t_screen_rect rect, t_screen_rect const& clip, t_clip_list& clip_list)
	{
		rect.left--;
		rect.right++;
		rect.top--;
		rect.bottom++;
		if (rect.width() <= 10 || rect.height() <= 10)
		{
			if (intersect(rect, clip))
				clip_list += intersection(rect, clip);
		}
		else
		{
			t_screen_rect side(rect.left, rect.top, rect.right, rect.top + 2);

			if (intersect(side, clip))
				clip_list += intersection(side, clip);
			side.top = rect.bottom - 2;
			side.bottom = rect.bottom;
			if (intersect(side, clip))
				clip_list += intersection(side, clip);
			side.left = rect.left;
			side.right = rect.left + 2;
			side.top = rect.top + 2;
			side.bottom = rect.bottom - 2;
			if (intersect(side, clip))
				clip_list += intersection(side, clip);
			side.left = rect.right - 2;
			side.right = rect.right;
			if (intersect(side, clip))
				clip_list += intersection(side, clip);
		}
	}
}

void t_mini_map_renderer_client::on_rect_dirtied(t_screen_rect const& rect)
{
}

void t_mini_map_renderer_client::on_view_level_changed(int level)
{
}

void t_mini_map_renderer_client::on_view_resized(t_screen_point const& size)
{
}

class t_mini_map_renderer::t_impl
{
public:
	t_impl(t_mini_map_renderer& renderer, t_mini_map_renderer_client* client, t_abstract_adventure_map const& adventure_map,
	       int team);
	~t_impl();

	void          dirty(t_screen_rect const& rect);
	void          dirty(t_clip_list const& clip_list);
	void          draw(t_screen_rect const& rect);
	t_screen_rect get_object_extent(int object_id) const;
	void          invalidate_object(int object_id);
	void          on_adv_object_moved(int object_id);
	void          on_adv_object_placed(int object_id);
	void          on_moving_adv_object(int object_id);
	void          on_removing_adv_object(int object_id);
	void          on_terrain_changed(t_vector_set<t_map_point_2d> const& points);
	void          on_visibility_changed(int team, int level, t_vector_set<t_map_point_2d> const& points);
	void          refresh();

	t_mini_map_renderer&                             m_renderer;
	t_mini_map_renderer_client*                      m_client;
	t_abstract_adventure_map const&                  m_map;
	t_counted_ptr<t_map_data_map>                    m_map_data_map;
	t_map_data_map::iterator                         m_map_data;
	t_screen_rect                                    m_viewport_rect; // in points of the big view
	t_screen_point                                   m_view_size;
	int                                              m_view_level;
	int                                              m_team_view;
	t_shared_ptr<t_abstract_bitmap<unsigned short> > m_back_buffer;
	t_clip_list                                      m_dirty_list;
	t_counted_ptr<t_obstacle_brush_layer_map>        m_obstacle_brush_layer_map;
}; // SIZE(t_impl, 0x64)

VA(0x007a0120, 0x22a)
t_mini_map_renderer::t_impl::t_impl(t_mini_map_renderer& renderer, t_mini_map_renderer_client* client,
                                    t_abstract_adventure_map const& adventure_map, int team)
	: m_renderer(renderer), m_client(client), m_map(adventure_map), m_map_data_map(get_map_data_map_ptr()),
	  m_viewport_rect(0, 0, 0, 0), m_view_level(k_map_level_surface), m_team_view(team)
{
	m_map_data = m_map_data_map->find(&m_map);
	if (m_map_data == m_map_data_map->end())
	{
		t_counted_ptr<t_internal_map_data> map_data(new t_internal_map_data(m_map));

		map_data->add_renderer(&m_renderer, m_obstacle_brush_layer_map);
		m_map_data = m_map_data_map->insert(std::make_pair(&m_map, map_data)).first;
	}
	else
		m_map_data->second->add_renderer(&m_renderer, m_obstacle_brush_layer_map);
}

t_mini_map_renderer::t_impl::~t_impl()
{
	if (m_map_data->second->remove_renderer(&m_renderer) == 0)
		m_map_data_map->erase(m_map_data);
}

void t_mini_map_renderer::t_impl::dirty(t_screen_rect const& rect)
{
	m_dirty_list += rect;
	m_renderer.on_rect_dirtied(rect);
}

void t_mini_map_renderer::t_impl::dirty(t_clip_list const& clip_list)
{
	m_dirty_list += clip_list;

	std::list<t_screen_rect>::const_iterator rect = clip_list.begin();
	std::list<t_screen_rect>::const_iterator stop = clip_list.end();

	for (; rect != stop; ++rect)
		m_renderer.on_rect_dirtied(*rect);
}

VA(0x007a0350, 0x11e)
void t_mini_map_renderer::t_impl::on_terrain_changed(t_vector_set<t_map_point_2d> const& points)
{
	t_vector_set<t_map_point_2d>::const_iterator point = points.begin();

	if (point != points.end())
	{
		t_screen_rect rect = m_renderer.get_tile_rect(*point);

		for (++point; point != points.end(); ++point)
			rect = get_extent(rect, m_renderer.get_tile_rect(*point));

		t_screen_rect view_rect(t_screen_point(0, 0), m_view_size);

		if (intersect(rect, view_rect))
			dirty(intersection(rect, view_rect));
	}
}

void t_mini_map_renderer::t_impl::on_visibility_changed(int team, int level, t_vector_set<t_map_point_2d> const& points)
{
	if (team == m_team_view && level == m_view_level)
		on_terrain_changed(points);
}

// Draws the tiles inside of the rectangle, and over them the frame of the part that
// the adventure window shows.
//
// The point (x, y) of a picture of width and height shows the tile
//
//     row    = map_size * (y / height - x / width + 1) / 2
//     column = map_size * (y / height + x / width) / 2
//
// With 76 tiles on a side the upper left point shows row 38 and column 0, the middle one row 38 and
// column 38. line_start and start are these two numbers multiplied by 2 * width * height: so the
// next point takes one addition, and nothing is lost before the division.
//
// Evidence: the local pointer to the tile color map. The number of variables in front decides the
// order of a product in view_to_mini, which is copied here; with the pointer it is the game's with
// both compilers. The debug build had no tile colors yet.
VA(0x007a0470, 0x382)
void t_mini_map_renderer::t_impl::draw(t_screen_rect const& rect)
{
	if (m_back_buffer.get() == NULL)
		return;
	if (m_team_view != k_team_view_nothing)
	{
		t_shroud_transition_map const* shroud_transition_map;

		if (m_team_view >= 0)
			shroud_transition_map = m_map.get_shroud_transition_map_ptr(m_team_view);
		else
			shroud_transition_map = NULL;

		std::vector<unsigned short>       tile_colors;
		t_obstacle_brush_layer_map const* layer_map = m_obstacle_brush_layer_map.get();

		if (layer_map != NULL)
			build_obstacle_brush_layer_colors(layer_map->get_max_layer() + 1, tile_colors);

		int                  map_size = m_map.get_size();
		int                  view_area = m_view_size.x * m_view_size.y;
		int                  down_step = m_view_size.x * map_size;
		int                  right_step = m_view_size.y * map_size;
		unsigned short*      line = m_back_buffer->advance_line(m_back_buffer->get_data_ptr(), rect.top) + rect.left;
		t_screen_point       point;
		t_map_point_2d       line_start(map_size * (rect.top * m_view_size.x - rect.left * m_view_size.y + view_area),
		                                map_size * (rect.top * m_view_size.x + rect.left * m_view_size.y));

		for (point.y = rect.top; point.y < rect.bottom; point.y++)
		{
			t_map_point_2d  start = line_start;
			unsigned short* dest = line;

			for (point.x = rect.left; point.x < rect.right; point.x++)
			{
				t_level_map_point_2d map_point(start / (view_area * 2), m_view_level);

				*dest++ = get_color(m_map, shroud_transition_map, m_obstacle_brush_layer_map.get(), tile_colors,
				                    m_team_view, map_point, (point.x & 1) != 0, (point.y & 1) != 0);
				start.column += right_step;
				start.row -= right_step;
			}
			line_start.column += down_step;
			line_start.row += down_step;
			line = m_back_buffer->advance_line(line);
		}

		t_screen_rect frame = m_renderer.view_to_mini(m_viewport_rect);

		frame.left--;
		frame.right++;
		frame.top--;
		frame.bottom++;
		if (intersect(frame, rect))
		{
			unsigned short black = convert_to_16_bit(0, 0, 0);
			unsigned short white = convert_to_16_bit(255, 255, 255);

			draw_rect(frame, *m_back_buffer, black, rect);
			frame.left++;
			frame.right--;
			frame.top++;
			frame.bottom--;
			draw_rect(frame, *m_back_buffer, white, rect);
		}
	}
	else
		fill(*m_back_buffer, rect, k_black);
}

// The area of all tiles below the object, rounded up to whole points. A corner of a tile lies at
//
//     x = width * (column - row + map_size / 2) / map_size
//     y = height * (row + column - map_size / 2) / map_size
//
// The corners of its footprint give the four sides of the rectangle:
//
//     +------+    top       the y of point
//     | /\   |
//     |/  \  |    left      the x of point + size.row
//     |\   \ |
//     | \   \|    right     the x of point + size.column
//     |  \  /|
//     |   \/ |
//     +------+    bottom    the y of point + size
VA(0x007a0800, 0xe4)
t_screen_rect t_mini_map_renderer::t_impl::get_object_extent(int object_id) const
{
	int                          map_size = m_map.get_size();
	t_abstract_adv_object const& object = m_map.get_object(object_id);
	t_map_point_2d const&        size = object.get_footprint().get_size();
	t_map_point_2d const&        point = m_map.get_object_pos(object_id);
	t_map_point_2d               left(point.row + size.row, point.column);
	t_map_point_2d               right(point.row, point.column + size.column);
	t_map_point_2d               bottom = point + size;

	return t_screen_rect(((left.column - left.row) * 2 + map_size) * m_view_size.x / (map_size * 2),
	                     ((point.row + point.column) * 2 * m_view_size.y - map_size * m_view_size.y) / (map_size * 2),
	                     (((right.column - right.row) * 2 + map_size) * m_view_size.x + map_size * 2 - 1) / (map_size * 2),
	                     ((bottom.row + bottom.column) * 2 * m_view_size.y - map_size * m_view_size.y + map_size * 2 - 1)
	                         / (map_size * 2));
}

void t_mini_map_renderer::t_impl::invalidate_object(int object_id)
{
	t_level_map_point_2d const& point = m_map.get_object_pos(object_id);

	if (point.level != m_view_level)
		return;

	t_screen_rect view_rect(t_screen_point(0, 0), m_view_size);
	t_screen_rect rect = get_object_extent(object_id);

	if (intersect(rect, view_rect))
		dirty(intersection(rect, view_rect));
}

void t_mini_map_renderer::t_impl::on_adv_object_moved(int object_id)
{
	invalidate_object(object_id);
}

void t_mini_map_renderer::t_impl::on_adv_object_placed(int object_id)
{
	invalidate_object(object_id);
}

void t_mini_map_renderer::t_impl::on_moving_adv_object(int object_id)
{
	invalidate_object(object_id);
}

void t_mini_map_renderer::t_impl::on_removing_adv_object(int object_id)
{
	invalidate_object(object_id);
}

void t_mini_map_renderer::t_impl::refresh()
{
	dirty(t_screen_rect(0, 0, m_view_size.x, m_view_size.y));
}

// Evidence: the debug build has it in front of add_renderer. Complete, which added the third
// member, has it here: the destructor that the compiler makes for the class stands behind
// get_object_extent, and with a constructor above its caller the state of the unwinding is stored
// before the members and not behind them.
t_internal_map_data::t_internal_map_data(t_abstract_adventure_map const& adventure_map)
	: m_map(adventure_map)
{
}

// Dead in retail (never called): only the editor calls it.
void t_internal_map_data::clear_obstacle_brush_layer_map()
{
	t_vector_set<t_map_point_2d> points;

	if (m_obstacle_brush_layer_map != NULL)
	{
		t_isometric_map<int> const& layers = m_obstacle_brush_layer_map->get_layers();
		t_isometric_map<int>        no_layers(layers.get_size(), layers.get_levels(), 1,
		                                      t_obstacle_brush_layer_map::k_no_layer);

		points.swap(get_differing_points(layers, no_layers));
		m_obstacle_brush_layer_map = NULL;

		t_vector_set<t_mini_map_renderer*>::const_iterator renderer;

		for (renderer = m_renderers.begin(); renderer != m_renderers.end(); ++renderer)
		{
			t_mini_map_renderer::t_impl& impl = *(*renderer)->m_impl;

			impl.m_obstacle_brush_layer_map = NULL;
			impl.on_terrain_changed(points);
		}
	}
}

void t_internal_map_data::on_adv_object_moved(int object_id)
{
	t_vector_set<t_mini_map_renderer*>::const_iterator stop = m_renderers.end();
	t_vector_set<t_mini_map_renderer*>::const_iterator renderer = m_renderers.begin();

	for (; renderer != stop; ++renderer)
		(*renderer)->m_impl->on_adv_object_moved(object_id);
}

void t_internal_map_data::on_adv_object_placed(int object_id)
{
	t_vector_set<t_mini_map_renderer*>::const_iterator stop = m_renderers.end();
	t_vector_set<t_mini_map_renderer*>::const_iterator renderer = m_renderers.begin();

	for (; renderer != stop; ++renderer)
		(*renderer)->m_impl->on_adv_object_placed(object_id);
}

void t_internal_map_data::on_moving_adv_object(int object_id)
{
	t_vector_set<t_mini_map_renderer*>::const_iterator stop = m_renderers.end();
	t_vector_set<t_mini_map_renderer*>::const_iterator renderer = m_renderers.begin();

	for (; renderer != stop; ++renderer)
		(*renderer)->m_impl->on_moving_adv_object(object_id);
}

void t_internal_map_data::on_removing_adv_object(int object_id)
{
	t_vector_set<t_mini_map_renderer*>::const_iterator stop = m_renderers.end();
	t_vector_set<t_mini_map_renderer*>::const_iterator renderer = m_renderers.begin();

	for (; renderer != stop; ++renderer)
		(*renderer)->m_impl->on_removing_adv_object(object_id);
}

// Dead in retail (never called): only the editor calls it.
void t_internal_map_data::on_terrain_changed(int level, t_vector_set<t_map_point_2d> const& points)
{
	t_vector_set<t_mini_map_renderer*>::const_iterator stop = m_renderers.end();
	t_vector_set<t_mini_map_renderer*>::const_iterator renderer = m_renderers.begin();

	for (; renderer != stop; ++renderer)
	{
		t_mini_map_renderer::t_impl& impl = *(*renderer)->m_impl;

		if (level == impl.m_view_level)
			impl.on_terrain_changed(points);
	}
}

void t_internal_map_data::on_visibility_changed(int team, int level, t_vector_set<t_map_point_2d> const& points)
{
	t_vector_set<t_mini_map_renderer*>::const_iterator stop = m_renderers.end();
	t_vector_set<t_mini_map_renderer*>::const_iterator renderer = m_renderers.begin();

	for (; renderer != stop; ++renderer)
		(*renderer)->m_impl->on_visibility_changed(team, level, points);
}

void t_internal_map_data::refresh()
{
	t_vector_set<t_mini_map_renderer*>::const_iterator stop = m_renderers.end();
	t_vector_set<t_mini_map_renderer*>::const_iterator renderer = m_renderers.begin();

	for (; renderer != stop; ++renderer)
		(*renderer)->m_impl->refresh();
}

// Dead in retail (never called): only the editor calls it.
void t_internal_map_data::set_obstacle_brush_layer_map(t_obstacle_brush_layer_map const& layer_map)
{
	t_vector_set<t_map_point_2d> points;
	t_isometric_map<int> const&  layers = layer_map.get_layers();

	if (m_obstacle_brush_layer_map != NULL)
	{
		t_isometric_map<int> const& old_layers = m_obstacle_brush_layer_map->get_layers();

		points.swap(get_differing_points(old_layers, layers));
	}
	else
		points.swap(get_differing_points(layers, t_isometric_map<int>(layers.get_size(), layers.get_levels(), 1,
		                                                              t_obstacle_brush_layer_map::k_no_layer)));
	m_obstacle_brush_layer_map = new t_obstacle_brush_layer_map(layer_map);

	t_vector_set<t_mini_map_renderer*>::const_iterator renderer;

	for (renderer = m_renderers.begin(); renderer != m_renderers.end(); ++renderer)
	{
		t_mini_map_renderer::t_impl& impl = *(*renderer)->m_impl;

		impl.m_obstacle_brush_layer_map = m_obstacle_brush_layer_map;
		impl.on_terrain_changed(points);
	}
}

// Dead in retail (never called): only the editor calls it.
void t_mini_map_renderer::clear_obstacle_brush_layer_map(t_abstract_adventure_map const& adventure_map)
{
	t_internal_map_data* map_data = get_map_data_ptr(adventure_map);

	if (map_data != NULL)
		map_data->clear_obstacle_brush_layer_map();
}

VA(0x007a0990, 0xef)
void t_mini_map_renderer::on_adv_object_moved(t_abstract_adventure_map const& adventure_map, int object_id)
{
	t_internal_map_data* map_data = get_map_data_ptr(adventure_map);

	if (map_data != NULL)
		map_data->on_adv_object_moved(object_id);
}

void t_mini_map_renderer::on_adv_object_placed(t_abstract_adventure_map const& adventure_map, int object_id)
{
	t_internal_map_data* map_data = get_map_data_ptr(adventure_map);

	if (map_data != NULL)
		map_data->on_adv_object_placed(object_id);
}

void t_mini_map_renderer::on_moving_adv_object(t_abstract_adventure_map const& adventure_map, int object_id)
{
	t_internal_map_data* map_data = get_map_data_ptr(adventure_map);

	if (map_data != NULL)
		map_data->on_moving_adv_object(object_id);
}

void t_mini_map_renderer::on_removing_adv_object(t_abstract_adventure_map const& adventure_map, int object_id)
{
	t_internal_map_data* map_data = get_map_data_ptr(adventure_map);

	if (map_data != NULL)
		map_data->on_removing_adv_object(object_id);
}

// Dead in retail (never called): only the editor calls it.
void t_mini_map_renderer::on_terrain_changed(t_abstract_adventure_map const& adventure_map, int level,
                                             t_vector_set<t_map_point_2d> const& points)
{
	t_internal_map_data* map_data = get_map_data_ptr(adventure_map);

	if (map_data != NULL)
		map_data->on_terrain_changed(level, points);
}

VA(0x007a0a80, 0x4e)
void t_mini_map_renderer::on_visibility_changed(t_abstract_adventure_map const& adventure_map, int team, int level,
                                                t_vector_set<t_map_point_2d> const& points)
{
	t_internal_map_data* map_data = get_map_data_ptr(adventure_map);

	if (map_data != NULL)
		map_data->on_visibility_changed(team, level, points);
}

// Dead in retail (never called).
void t_mini_map_renderer::refresh(t_abstract_adventure_map const& adventure_map)
{
	t_internal_map_data* map_data = get_map_data_ptr(adventure_map);

	if (map_data != NULL)
		map_data->refresh();
}

// Dead in retail (never called): only the editor calls it.
void t_mini_map_renderer::set_obstacle_brush_layer_map(t_abstract_adventure_map const&   adventure_map,
                                                       t_obstacle_brush_layer_map const& layer_map)
{
	t_internal_map_data* map_data = get_map_data_ptr(adventure_map);

	if (map_data != NULL)
		map_data->set_obstacle_brush_layer_map(layer_map);
}

VA(0x007a0ad0, 0x68)
t_mini_map_renderer::t_mini_map_renderer(t_abstract_adventure_map const& adventure_map, int team)
	: m_impl(new t_impl(*this, NULL, adventure_map, team))
{
}

VA(0x007a0b60, 0x6b)
t_mini_map_renderer::t_mini_map_renderer(t_mini_map_renderer_client& client, t_abstract_adventure_map const& adventure_map,
                                         int team)
	: m_impl(new t_impl(*this, &client, adventure_map, team))
{
}

VA(0x007a0bd0, 0x12c)
t_mini_map_renderer::~t_mini_map_renderer()
{
}

t_abstract_adventure_map const& t_mini_map_renderer::get_adventure_map() const
{
	return m_impl->m_map;
}

int t_mini_map_renderer::get_view_level() const
{
	return m_impl->m_view_level;
}

VA(0x007a0d00, 0x15)
t_screen_point t_mini_map_renderer::get_view_size() const
{
	return m_impl->m_view_size;
}

VA(0x007a0d20, 0x7)
t_screen_rect const& t_mini_map_renderer::get_viewport_rect() const
{
	return m_impl->m_viewport_rect;
}

VA(0x007a0d30, 0x13e)
void t_mini_map_renderer::resize(t_screen_point const& size)
{
	assert(size.x >= 0 && size.y >= 0);

	t_impl& impl = *m_impl;

	if (size == impl.m_view_size)
		return;
	impl.m_view_size = size;
	on_view_resized(impl.m_view_size);
	if (impl.m_view_size.x > 0 && impl.m_view_size.y > 0)
	{
		impl.m_back_buffer = create_back_buffer(impl.m_view_size);
		assert(impl.m_back_buffer->get_width() == impl.m_view_size.x && impl.m_back_buffer->get_height() == impl.m_view_size.y);
		impl.dirty(t_screen_rect(0, 0, impl.m_view_size.x, impl.m_view_size.y));
	}
	else
		impl.m_back_buffer = NULL;
}

VA(0x007a0e70, 0x4b)
void t_mini_map_renderer::set_team_view(int team)
{
	t_impl& impl = *m_impl;

	if (team != impl.m_team_view)
	{
		impl.m_team_view = team;
		impl.refresh();
	}
}

VA(0x007a0ec0, 0x59)
void t_mini_map_renderer::set_view_level(int level)
{
	t_impl& impl = *m_impl;

	assert(level >= 0 && level < impl.m_map.get_num_levels());
	if (level == impl.m_view_level)
		return;
	impl.m_view_level = level;
	on_view_level_changed(impl.m_view_level);
	if (impl.m_view_size.x > 0 && impl.m_view_size.y > 0)
		impl.dirty(t_screen_rect(0, 0, impl.m_view_size.x, impl.m_view_size.y));
}

// The rectangle is in points of the big view.
VA(0x007a0f20, 0x200)
void t_mini_map_renderer::set_viewport_rect(t_screen_rect const& rect)
{
	t_impl& impl = *m_impl;

	if (rect == impl.m_viewport_rect)
		return;

	t_screen_rect old_rect = view_to_mini(impl.m_viewport_rect);
	t_screen_rect new_rect = view_to_mini(rect);

	impl.m_viewport_rect = rect;
	if (new_rect != old_rect)
	{
		t_screen_rect view_rect(t_screen_point(0, 0), impl.m_view_size);
		t_clip_list   clip_list;

		invalidate_viewport_rect(old_rect, view_rect, clip_list);
		invalidate_viewport_rect(new_rect, view_rect, clip_list);
		impl.dirty(clip_list);
	}
}

VA(0x007a1120, 0x8c)
void t_mini_map_renderer::update(t_screen_rect const& rect)
{
	t_impl&                                  impl = *m_impl;
	t_clip_list const&                       clip_list = intersection(impl.m_dirty_list, rect);
	std::list<t_screen_rect>::const_iterator iterator = clip_list.begin();
	std::list<t_screen_rect>::const_iterator stop = clip_list.end();

	for (; iterator != stop; ++iterator)
		impl.draw(*iterator);
	impl.m_dirty_list -= rect;
}

VA(0x007a11b0, 0x25)
t_shared_ptr<t_abstract_bitmap<unsigned short> > t_mini_map_renderer::create_back_buffer(t_screen_point const& size)
{
	t_mini_map_renderer_client* client = m_impl->m_client;

	assert(client != NULL);
	return client->create_back_buffer(size);
}

VA(0x007a11e0, 0x13)
void t_mini_map_renderer::on_rect_dirtied(t_screen_rect const& rect)
{
	t_mini_map_renderer_client* client = m_impl->m_client;

	assert(client != NULL);
	client->on_rect_dirtied(rect);
}

VA(0x007a1200, 0x13)
void t_mini_map_renderer::on_view_level_changed(int level)
{
	t_mini_map_renderer_client* client = m_impl->m_client;

	assert(client != NULL);
	client->on_view_level_changed(level);
}

VA(0x007a1220, 0x13)
void t_mini_map_renderer::on_view_resized(t_screen_point const& size)
{
	t_mini_map_renderer_client* client = m_impl->m_client;

	assert(client != NULL);
	client->on_view_resized(size);
}

VA(0x007a1240, 0x98)
t_screen_rect t_mini_map_renderer::get_tile_rect(t_map_point_2d const& point) const
{
	t_impl& impl = *m_impl;
	int     map_size = impl.m_map.get_size();

	return t_screen_rect(((point.column - (point.row + 1)) * 2 + map_size) * impl.m_view_size.x / (map_size * 2),
	                     ((point.row + point.column) * 2 * impl.m_view_size.y - map_size * impl.m_view_size.y) / (map_size * 2),
	                     ((((point.column + 1) - point.row) * 2 + map_size) * impl.m_view_size.x + map_size * 2 - 1) / (map_size * 2),
	                     (((point.row + 1) + (point.column + 1)) * 2 * impl.m_view_size.y - map_size * impl.m_view_size.y
	                      + map_size * 2 - 1)
	                         / (map_size * 2));
}

// Dead in retail (never called).
t_screen_point t_mini_map_renderer::view_to_mini(t_screen_point const& point) const
{
	t_impl&        impl = *m_impl;
	t_screen_point map_view_size = impl.m_map.get_view_size();

	return t_screen_point(point.x * impl.m_view_size.x / map_view_size.x, point.y * impl.m_view_size.y / map_view_size.y);
}

t_screen_rect t_mini_map_renderer::view_to_mini(t_screen_rect const& rect) const
{
	t_impl&        impl = *m_impl;
	t_screen_point map_view_size = impl.m_map.get_view_size();

	return t_screen_rect(rect.left * impl.m_view_size.x / map_view_size.x, rect.top * impl.m_view_size.y / map_view_size.y,
	                     rect.right * impl.m_view_size.x / map_view_size.x,
	                     rect.bottom * impl.m_view_size.y / map_view_size.y);
}

VA(0x007a12e0, 0x45)
t_screen_point t_mini_map_renderer::mini_to_view(t_screen_point const& point) const
{
	t_impl&        impl = *m_impl;
	t_screen_point map_view_size = impl.m_map.get_view_size();

	return t_screen_point(point.x * map_view_size.x / impl.m_view_size.x, point.y * map_view_size.y / impl.m_view_size.y);
}

// Dead in retail (never called).
t_screen_rect t_mini_map_renderer::mini_to_view(t_screen_rect const& rect) const
{
	t_impl&        impl = *m_impl;
	t_screen_point map_view_size = impl.m_map.get_view_size();

	return t_screen_rect(rect.left * map_view_size.x / impl.m_view_size.x, rect.top * map_view_size.y / impl.m_view_size.y,
	                     rect.right * map_view_size.x / impl.m_view_size.x,
	                     rect.bottom * map_view_size.y / impl.m_view_size.y);
}
