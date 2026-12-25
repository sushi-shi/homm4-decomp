// Draws the ground: the terrains, the roads and the transitions between them.
//
// The adventure map and the battlefield have different classes for their tiles. So the functions
// are templates: a t_map has get_metatile_map, get_screen_point, get_size, get_tile,
// get_tile_vertex_quad, get_view_size and is_valid.
#ifndef DRAW_TERRAIN_H
#define DRAW_TERRAIN_H

#include <assert.h>

#include "abstract_bitmap.h"
#include "abstract_tile.h"
#include "adv_map_point.h"
#include "cached_ptr.h"
#include "draw_adventure_tile.h"
#include "map_point_2d.h"
#include "metatile_map.h"
#include "metatile_texture.h"
#include "metatile_texture_cache.h"
#include "quad.h"
#include "screen_point.h"
#include "screen_rect.h"
#include "terrain.h"
#include "transition_mask.h"
#include "transitions.h"
#include "va.h"

// The greatest height of a corner. So much space the highest tiles of a map need
// above its upper edge.
int const k_max_tile_height = 255;

namespace draw_terrain_details
{
	// Whether the metatiles of the terrain overlap at random. The others lie side by side.
	inline bool is_terrain_type_overlapped(t_terrain_type terrain)
	{
		DATA(0x0097d224)
		static bool const k_terrain_type_overlapped_array[k_terrain_count] = {
			true,  true,  true,  true,  true, true, true, true, true, true, true, true,
			false, false, false, true,  true, true, true
		};

		assert(terrain >= 0 && terrain < k_terrain_count);
		return k_terrain_type_overlapped_array[terrain];
	}

	void draw_grid(t_quad<int> const& elevations, t_abstract_bitmap<unsigned short>& dest, t_screen_point const& pos,
	               t_screen_rect const& draw_rect);

	// The part of a metatile that shows on the tile.
	template <class t_map>
	t_adventure_tile_texture const& get_terrain_texture(t_map map, t_terrain_type terrain, int terrain_subtype,
	                                                    t_level_map_point_2d const& point,
	                                                    t_map_point_2d const&       metatile_point,
	                                                    unsigned short const*&      palette)
	{
		t_level_map_point_2d                   level_metatile_point(metatile_point, point.level);
		t_metatile_map const&                  metatile_map = map.get_metatile_map();
		t_metatile_map::t_metatile_info const& metatile_info = metatile_map.get_metatile_info(level_metatile_point);
		t_map_point_2d offset = is_terrain_type_overlapped(terrain) ? metatile_info.get_offset() : t_map_point_2d(1, 1);
		int            texture_num = metatile_info.get_texture_num(terrain, terrain_subtype);
		t_cached_ptr<t_metatile_texture> texture_ptr = get_metatile_texture(terrain, terrain_subtype, texture_num);
		t_metatile_texture const&        texture = *texture_ptr;

		t_map_point_2d texture_pos = point;

		texture_pos.row -= level_metatile_point.row * k_tiles_per_metatile + offset.row - k_tiles_per_metatile;
		texture_pos.column -= level_metatile_point.column * k_tiles_per_metatile + offset.column - k_tiles_per_metatile;
		palette = texture.get_palette();
		return texture.get_adventure_tile_texture(texture_pos);
	}

	template <class t_map>
	t_adventure_tile_texture const& get_road_texture(t_map map, t_road_type road_type, t_level_map_point_2d const& point,
	                                                 t_map_point_2d const& metatile_point, unsigned short const*& palette)
	{
		t_level_map_point_2d                   level_metatile_point(metatile_point, point.level);
		t_metatile_map const&                  metatile_map = map.get_metatile_map();
		t_metatile_map::t_metatile_info const& metatile_info = metatile_map.get_metatile_info(level_metatile_point);
		t_map_point_2d                         offset = metatile_info.get_offset();
		int                                    texture_num = metatile_info.get_texture_num(road_type);
		t_cached_ptr<t_metatile_texture>       texture_ptr = get_metatile_texture(road_type, texture_num);
		t_metatile_texture const&              texture = *texture_ptr;

		t_map_point_2d texture_pos = point;

		texture_pos.row -= level_metatile_point.row * k_tiles_per_metatile + offset.row - k_tiles_per_metatile;
		texture_pos.column -= level_metatile_point.column * k_tiles_per_metatile + offset.column - k_tiles_per_metatile;
		palette = texture.get_palette();
		return texture.get_adventure_tile_texture(texture_pos);
	}

	// One terrain, on the screen or into a tile that several are mixed in.
	template <class t_map>
	void draw_tile_layer(t_map map, t_level_map_point_2d const& point, t_terrain_type terrain, int terrain_subtype,
	                     t_quad<int> const& heights, t_quad<int> const& light, t_abstract_bitmap<unsigned short>& dest,
	                     t_screen_point const& pos, t_screen_rect const& clip_rect)
	{
		if (is_terrain_type_overlapped(terrain))
		{
			t_metatile_map const&              metatile_map = map.get_metatile_map();
			t_metatile_map::t_tile_info const& tile_info = metatile_map.get_tile_info(point);
			int                                metatile_count = tile_info.get_intersecting_metatile_count();

			for (int i = 0; i < metatile_count; i++)
			{
				unsigned short const*           palette;
				t_map_point_2d                  metatile_point = tile_info.get_intersecting_metatile_point(i);
				t_adventure_tile_texture const& texture = get_terrain_texture<t_map>(map, terrain, terrain_subtype, point, metatile_point, palette);

				draw_adventure_tile(texture, palette, dest, pos, clip_rect, heights, light);
			}
		}
		else
		{
			unsigned short const*           palette;
			t_map_point_2d                  metatile_point = point / k_tiles_per_metatile;
			t_adventure_tile_texture const& texture =
				get_terrain_texture<t_map>(map, terrain, terrain_subtype, point, metatile_point, palette);

			draw_adventure_tile(texture, palette, dest, pos, clip_rect, heights, light);
		}
	}

	template <class t_map>
	void draw_tile_layer(t_map map, t_level_map_point_2d const& point, t_terrain_type terrain, int terrain_subtype,
	                     t_composite_tile_texture& dest, t_screen_point const& pos, t_screen_rect const& clip_rect)
	{
		int start_column = clip_rect.left - pos.x;

		if (start_column < 0)
			start_column = 0;

		int stop_column = clip_rect.right - pos.x;

		if (stop_column > k_adventure_tile_width)
			stop_column = k_adventure_tile_width;

		if (is_terrain_type_overlapped(terrain))
		{
			t_metatile_map const&              metatile_map = map.get_metatile_map();
			t_metatile_map::t_tile_info const& tile_info = metatile_map.get_tile_info(point);
			int                                metatile_count = tile_info.get_intersecting_metatile_count();

			for (int i = 0; i < metatile_count; i++)
			{
				unsigned short const*           palette;
				t_map_point_2d                  metatile_point = tile_info.get_intersecting_metatile_point(i);
				t_adventure_tile_texture const& texture = get_terrain_texture<t_map>(map, terrain, terrain_subtype, point, metatile_point, palette);

				draw_adventure_tile(texture, palette, dest, start_column, stop_column);
			}
		}
		else
		{
			unsigned short const*           palette;
			t_map_point_2d                  metatile_point = point / k_tiles_per_metatile;
			t_adventure_tile_texture const& texture =
				get_terrain_texture<t_map>(map, terrain, terrain_subtype, point, metatile_point, palette);

			draw_adventure_tile(texture, palette, dest, start_column, stop_column);
		}
	}

	template <class t_map>
	void draw_road_layer(t_map map, t_level_map_point_2d const& point, t_road_type road_type, t_composite_tile_texture& dest,
	                     t_screen_point const& pos, t_screen_rect const& clip_rect)
	{
		int start_column = clip_rect.left - pos.x;

		if (start_column < 0)
			start_column = 0;

		int stop_column = clip_rect.right - pos.x;

		if (stop_column > k_adventure_tile_width)
			stop_column = k_adventure_tile_width;

		t_metatile_map const&              metatile_map = map.get_metatile_map();
		t_metatile_map::t_tile_info const& tile_info = metatile_map.get_tile_info(point);
		int                                metatile_count = tile_info.get_intersecting_metatile_count();

		for (int i = 0; i < metatile_count; i++)
		{
			unsigned short const*           palette;
			t_map_point_2d                  metatile_point = tile_info.get_intersecting_metatile_point(i);
			t_adventure_tile_texture const& texture =
				get_road_texture<t_map>(map, road_type, point, metatile_point, palette);

			draw_adventure_tile(texture, palette, dest, start_column, stop_column);
		}
	}

	// The terrains of the neighbors that reach into the tile. A soft mask mixes its terrain with
	// what lies below. If several metatiles show, they would be mixed one with the other; so
	// they are put together first.
	template <class t_map>
	void draw_terrain_transitions(t_map map, t_level_map_point_2d const& point, t_abstract_tile const& tile,
	                              t_quad<int> const& heights, t_quad<int> const& light,
	                              t_abstract_bitmap<unsigned short>& dest, t_screen_point const& pos,
	                              t_screen_rect const& clip_rect)
	{
		int transition_count = tile.get_terrain_transition_count();

		if (transition_count <= 0)
			return;

		t_metatile_map const&              metatile_map = map.get_metatile_map();
		t_metatile_map::t_tile_info const& tile_info = metatile_map.get_tile_info(point);
		int                                metatile_count = tile_info.get_intersecting_metatile_count();

		for (int i = 0; i < transition_count; i++)
		{
			t_terrain_transition const& transition = tile.get_terrain_transition(i);
			t_transition_mask const&    mask = g_transition_masks[transition.get_mask_set()][transition.get_id()];
			t_terrain_type              terrain = transition.get_terrain();

			if (is_terrain_type_overlapped(terrain))
			{
				if (mask.get_bits() == 4 && metatile_count > 1)
				{
					static t_composite_tile_texture composite_buffer;

					draw_tile_layer<t_map>(map, point, terrain, transition.get_terrain_subtype(), composite_buffer, pos, clip_rect);
					draw_adventure_tile(composite_buffer, dest, pos, clip_rect, heights, light, mask);
				}
				else
				{
					for (int j = 0; j < metatile_count; j++)
					{
						unsigned short const*           palette;
						t_map_point_2d                  metatile_point = tile_info.get_intersecting_metatile_point(j);
						t_adventure_tile_texture const& texture =
							get_terrain_texture<t_map>(map, terrain, transition.get_terrain_subtype(), point,
						                        metatile_point, palette);

						draw_adventure_tile(texture, palette, dest, pos, clip_rect, heights, light, mask);
					}
				}
			}
			else
			{
				unsigned short const*           palette;
				t_map_point_2d                  metatile_point = point / k_tiles_per_metatile;
				t_adventure_tile_texture const& texture = get_terrain_texture<t_map>(
					map, terrain, transition.get_terrain_subtype(), point, metatile_point, palette);

				draw_adventure_tile(texture, palette, dest, pos, clip_rect, heights, light, mask);
			}
		}
	}

	// A road tile is mixed on its own: the road, what reaches into it from other roads,
	// and without the pixels where the ground shows. A tile without a road has only the
	// ends of the roads beside it.
	template <class t_map>
	void draw_road(t_map map, t_level_map_point_2d const& point, t_abstract_tile const& tile, t_quad<int> const& heights,
	               t_quad<int> const& light, t_abstract_bitmap<unsigned short>& dest, t_screen_point const& pos,
	               t_screen_rect const& clip_rect)
	{
		t_road_type road_type = tile.get_road_type();

		if (road_type == k_road_none)
		{
			int transition_count = tile.get_road_transition_count();

			if (transition_count > 0)
			{
				t_metatile_map const&              metatile_map = map.get_metatile_map();
				t_metatile_map::t_tile_info const& tile_info = metatile_map.get_tile_info(point);
				int                                metatile_count = tile_info.get_intersecting_metatile_count();

				for (int i = 0; i < transition_count; i++)
				{
					t_road_transition const& transition = tile.get_road_transition(i);
					t_transition_mask const& mask = g_transition_masks[transition.get_mask_set()][transition.get_id()];
					t_road_type              transition_road_type = transition.get_road_type();

					assert(transition_road_type != k_road_none);
					assert(mask.get_bits() == 1);
					for (int j = 0; j < metatile_count; j++)
					{
						unsigned short const*           palette;
						t_map_point_2d                  metatile_point = tile_info.get_intersecting_metatile_point(j);
						t_adventure_tile_texture const& texture =
							get_road_texture<t_map>(map, transition_road_type, point, metatile_point, palette);

						draw_adventure_tile(texture, palette, dest, pos, clip_rect, heights, light, mask);
					}
				}
			}
		}
		else
		{
			t_metatile_map const&              metatile_map = map.get_metatile_map();
			t_metatile_map::t_tile_info const& tile_info = metatile_map.get_tile_info(point);
			int                                metatile_count = tile_info.get_intersecting_metatile_count();
			int                                transition_count = tile.get_road_transition_count();

			if (transition_count <= 0)
			{
				for (int i = 0; i < metatile_count; i++)
				{
					unsigned short const*           palette;
					t_map_point_2d                  metatile_point = tile_info.get_intersecting_metatile_point(i);
					t_adventure_tile_texture const& texture = get_road_texture<t_map>(map, road_type, point, metatile_point, palette);

					draw_adventure_tile(texture, palette, dest, pos, clip_rect, heights, light);
				}
			}
			else
			{
				static t_composite_tile_texture    composite_buffer;
				static t_composite_transition_mask composite_mask;

				int start_column = clip_rect.left - pos.x;

				if (start_column < 0)
					start_column = 0;

				int stop_column = clip_rect.right - pos.x;

				if (stop_column > k_adventure_tile_width)
					stop_column = k_adventure_tile_width;

				int column;

				for (column = start_column; column < stop_column; column++)
					composite_mask.get_column_mask(column) = 0xffffffff;

				for (int i = 0; i < metatile_count; i++)
				{
					unsigned short const*           palette;
					t_map_point_2d                  metatile_point = tile_info.get_intersecting_metatile_point(i);
					t_adventure_tile_texture const& texture = get_road_texture<t_map>(map, road_type, point, metatile_point, palette);

					draw_adventure_tile(texture, palette, composite_buffer, start_column, stop_column);
				}

				for (int j = 0; j < transition_count; j++)
				{
					t_road_transition const& transition = tile.get_road_transition(j);
					t_transition_mask const& mask = g_transition_masks[transition.get_mask_set()][transition.get_id()];
					t_road_type              transition_road_type = transition.get_road_type();

					if (transition_road_type != k_road_none)
					{
						if (mask.get_bits() == 4 && metatile_count > 1)
						{
							static t_composite_tile_texture inner_composite_buffer;

							draw_road_layer<t_map>(map, point, transition_road_type, inner_composite_buffer, pos, clip_rect);
							draw_adventure_tile(inner_composite_buffer, composite_buffer, start_column, stop_column, mask);
						}
						else
						{
							for (int k = 0; k < metatile_count; k++)
							{
								unsigned short const*           palette;
								t_map_point_2d                  metatile_point = tile_info.get_intersecting_metatile_point(k);
								t_adventure_tile_texture const& texture =
									get_road_texture<t_map>(map, transition_road_type, point, metatile_point, palette);

								draw_adventure_tile(texture, palette, composite_buffer, start_column, stop_column, mask);
							}
						}
					}
					else
					{
						assert(mask.get_bits() == 1);
						for (column = start_column; column < stop_column; column++)
							composite_mask.get_column_mask(column) &= ~mask.get_column_mask(column);
					}
				}
				draw_adventure_tile(composite_buffer, dest, pos, clip_rect, heights, light, composite_mask);
			}
		}
	}

	template <class t_map>
	void draw_tile(t_map map, t_level_map_point_2d const& point, t_abstract_bitmap<unsigned short>& dest,
	               t_screen_point const& pos, t_screen_rect const& clip_rect, bool grid)
	{
		t_abstract_tile const&                tile = map.get_tile(point);
		t_quad<t_abstract_tile_vertex const&> vertices = map.get_tile_vertex_quad(point);
		t_quad<int> heights(vertices.left.get_height(), vertices.top.get_height(), vertices.right.get_height(),
		                    vertices.bottom.get_height());
		t_quad<int> light(vertices.left.get_light(), vertices.top.get_light(), vertices.right.get_light(),
		                  vertices.bottom.get_light());

		if (tile.get_rock_terrain_type() == k_rock_none || tile.has_rock_terrain_transition())
		{
			if (tile.get_road_type() == k_road_none || tile.get_road_transition_count() > 0)
			{
				draw_tile_layer<t_map>(map, point, tile.get_terrain(), tile.get_terrain_subtype(), heights, light, dest, pos, clip_rect);
				draw_terrain_transitions<t_map>(map, point, tile, heights, light, dest, pos, clip_rect);
			}
			draw_road<t_map>(map, point, tile, heights, light, dest, pos, clip_rect);
			if (grid)
				draw_grid(heights, dest, pos, clip_rect);
		}
		else
			fill_adventure_tile(static_cast<unsigned short>(0), dest, pos, clip_rect, heights);
	}

	template <class t_map>
	class t_draw_tile_func
	{
	public:
		t_draw_tile_func(t_abstract_bitmap<unsigned short>& dest, bool grid);

		void operator()(t_map map, t_level_map_point_2d const& point, t_screen_point const& pos,
		                t_screen_rect const& clip_rect) const;

	private:
		t_abstract_bitmap<unsigned short>& m_dest;
		bool                               m_grid;
	};

	template <class t_map>
	inline t_draw_tile_func<t_map>::t_draw_tile_func(t_abstract_bitmap<unsigned short>& dest, bool grid)
		: m_dest(dest), m_grid(grid)
	{
	}

	template <class t_map>
	inline void t_draw_tile_func<t_map>::operator()(t_map map, t_level_map_point_2d const& point, t_screen_point const& pos,
	                                                t_screen_rect const& clip_rect) const
	{
		draw_tile<t_map>(map, point, m_dest, pos, clip_rect, m_grid);
	}
}

// Calls the function for each tile that shows in a part of the view, row by row of the screen. The
// upper left corner of the part lies at the point dest_pos of the picture.
//
//      0   1   2         The rows of the screen are the diagonals of the map. The odd ones stand
//    3   4   5   6       half a tile to the right; a high tile may show although its row lies
//      7   8   9         below the part.
//
template <class t_map, class t_func>
void enumerate_tile_points_within_screen_rect(t_map map, int level, t_screen_rect const& rect, t_screen_point const& dest_pos,
                                              t_func func)
{
	t_screen_point view_size = map.get_view_size();

	t_screen_rect  map_rect(0, -k_max_tile_height, view_size.x, view_size.y);

	if (!intersect(rect, map_rect))
		return;

	t_screen_rect  source_rect = rect;
	t_screen_point dest_point = dest_pos;

	if (source_rect.left < map_rect.left)
	{
		dest_point.x += map_rect.left - source_rect.left;
		source_rect.left = map_rect.left;
	}
	if (source_rect.top < map_rect.top)
	{
		dest_point.y += map_rect.top - source_rect.top;
		source_rect.top = map_rect.top;
	}
	if (source_rect.right > map_rect.right)
		source_rect.right = map_rect.right;
	if (source_rect.bottom > map_rect.bottom)
		source_rect.bottom = map_rect.bottom;

	t_screen_rect clip_rect(dest_point, source_rect.size());
	int           size = map.get_size();
	int           x = source_rect.left + (size * k_adventure_tile_width - view_size.x) / 2;
	int           y = (source_rect.top > 0 ? source_rect.top : 0) + (size * k_adventure_tile_height - view_size.y) / 2;

	t_map_point_2d row_point;
	int            row_sum = y / (k_adventure_tile_height / 2) - 1;
	int            column = (x + (row_sum - size + 1) * (k_adventure_tile_width / 2)) / k_adventure_tile_width;

	row_point.row = row_sum - column;
	row_point.column = column;

	t_screen_point row_pos = map.get_screen_point(row_point);

	row_pos += dest_point - source_rect.top_left();
	row_pos.x -= k_adventure_tile_width / 2;
	while (map.is_valid(row_point))
	{
		t_map_point_2d point = row_point;
		t_screen_point pos = row_pos;
		int            row_top = pos.y;

		while (pos.x < clip_rect.right && map.is_valid(point))
		{
			t_level_map_point_2d                  level_point(point, level);
			t_quad<t_abstract_tile_vertex const&> vertices = map.get_tile_vertex_quad(level_point);
			int                                   left_y = pos.y + k_adventure_tile_height / 2 - vertices.left.get_height();
			int                                   top_y = pos.y - vertices.top.get_height();
			int                                   right_y = pos.y + k_adventure_tile_height / 2 - vertices.right.get_height();
			int                                   bottom_y = pos.y + k_adventure_tile_height - vertices.bottom.get_height();

			if (left_y < top_y)
				top_y = left_y;
			else if (left_y > bottom_y)
				bottom_y = left_y;
			if (right_y < top_y)
				top_y = right_y;
			else if (right_y > bottom_y)
				bottom_y = right_y;
			if (top_y < row_top)
				row_top = top_y;
			if (top_y < clip_rect.bottom && bottom_y > clip_rect.top)
				func(map, level_point, pos, clip_rect);
			point.row--;
			point.column++;
			pos.x += k_adventure_tile_width;
		}
		if (row_top >= clip_rect.bottom)
			break;
		if (row_pos.x + k_adventure_tile_width / 2 > clip_rect.left)
		{
			row_point.row++;
			row_pos.x -= k_adventure_tile_width / 2;
		}
		else
		{
			row_point.column++;
			row_pos.x += k_adventure_tile_width / 2;
		}
		row_pos.y += k_adventure_tile_height / 2;
	}
}

template <class t_map>
void draw_terrain(t_map map, int level, t_screen_rect const& rect, t_abstract_bitmap<unsigned short>& dest,
                  t_screen_point const& dest_pos, bool grid)
{
	enumerate_tile_points_within_screen_rect<t_map>(map, level, rect, dest_pos, draw_terrain_details::t_draw_tile_func<t_map>(dest, grid));
}

#endif
