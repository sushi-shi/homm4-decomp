// Draws the adventure map: the ground, the objects, the darkness over what a team does not see, and
// the frame around the map.
//
// The map is a square that stands on a corner, and its view cuts the outermost tiles in half. The
// margins are what the ground leaves free above and below. They show the texture of the darkness.
//
//      +----------------+  k_max_tile_height above the level ground
//      |  __/\__        |  the border runs through the middle of the outermost tiles:
//      |_/      \_______|  straight on level ground, and higher where they lie on a hill
//
#include "precompiled.h"

#include "map_renderer.h"

#include <algorithm>
#include <iterator>
#include <map>
#include <string.h>

#include "abstract_adv_object.h"
#include "abstract_adventure_map.h"
#include "bitmap_group.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer.h"
#include "cached_ptr.h"
#include "clip_list.h"
#include "convert_16_bit.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "isometric_map.h"
#include "draw_adventure_tile.h"
#include "draw_terrain.h"
#include "expansion_version.h"
#include "footprint.h"
#include "game_time.h"
#include "idle_processor.h"
#include "installed_expansion.h"
#include "map_level.h"
#include "metatile_map.h"
#include "obstacle_brush_layer_colors.h"
#include "obstacle_brush_layer_map.h"
#include "owned_ptr.h"
#include "shroud_transition_map.h"
#include "sorted_clip_list.h"
#include "tile_size.h"
#include "transitions.h"
#include "uncopyable.h"
#include "vector_set.h"
#include "visibility_point.h"

namespace
{
	// The margins have two columns for each tile at the border: one for its left half
	// and one for its right half.
	int const k_margin_column_width = k_adventure_tile_width / 2;


	class t_adventure_metatile_map : public t_metatile_map
	{
	public:
		t_adventure_metatile_map(t_abstract_adventure_map const& adventure_map)
			: t_metatile_map(t_adventure_map_adapter(adventure_map), adventure_map.get_terrain_random_seed())
		{
		}

	private:
		class t_adventure_map_adapter : public t_metatile_map::t_abstract_tile_map
		{
		public:
			t_adventure_map_adapter(t_abstract_adventure_map const& adventure_map)
				: m_map(adventure_map)
			{
			}

			virtual void get_size(int& row_count, int& level_count) const;
			virtual void get_row_bounds(int row, int& start_column, int& stop_column) const;

		private:
			t_abstract_adventure_map const& m_map;
		};
	}; // SIZE(t_adventure_metatile_map, 0x8)

	VA(0x0077ad10, 0x23)
	void t_adventure_metatile_map::t_adventure_map_adapter::get_size(int& row_count, int& level_count) const
	{
		row_count = m_map.get_size();
		level_count = m_map.get_num_levels();
	}

	VA(0x0077ad40, 0x2b)
	void t_adventure_metatile_map::t_adventure_map_adapter::get_row_bounds(int row, int& start_column, int& stop_column) const
	{
		start_column = m_map.get_row_start(row);
		stop_column = m_map.get_row_end(row);
	}

	enum t_map_margin_type
	{
		k_map_margin_none,
		k_map_margin_top,
		k_map_margin_bottom
	};

	// Whether the tile is one of those at the upper or the lower border.
	//
	// Evidence: in on_terrain_changed_helper, which only the editor has kept, a copy of this has to
	// cost 4 to 14 more than without the else. Chosen for that, not proven: with a second `else` it
	// fits, too, and no release of the game can tell.
	t_map_margin_type compute_tile_point_margin_type(t_abstract_adventure_map const& adventure_map, t_map_point_2d const& point)
	{
		int size = adventure_map.get_size();
		int half_size = size / 2;
		int row_sum = point.row + point.column;

		if (row_sum == half_size - 1)
			return k_map_margin_top;
		else if (row_sum == half_size + size - 1)
			return k_map_margin_bottom;
		return k_map_margin_none;
	}

	// The tile at the border to which a column of the margin belongs.
	VA(0x0077ad70, 0x25)
	t_map_point_2d compute_top_margin_column_tile_point(t_abstract_adventure_map const& adventure_map, int column)
	{
		int half_size = adventure_map.get_size() / 2;
		int row = column >> 1;

		return t_map_point_2d(half_size - row - 1, row);
	}

	t_map_point_2d compute_bottom_margin_column_tile_point(t_abstract_adventure_map const& adventure_map, int column)
	{
		int half_size = adventure_map.get_size() / 2;

		return compute_top_margin_column_tile_point(adventure_map, column) + t_map_point_2d(half_size, half_size);
	}

	// The texture of the darkness. It is kept in the format of the screen.
	class t_shroud_bitmap : public t_memory_bitmap<unsigned short>, private t_pixel_mask_viewer
	{
	public:
		t_shroud_bitmap();

	private:
		void         init();
		virtual void on_pixel_masks_changed();
	};

	VA(0x0077ada0, 0x1b0)
	t_shroud_bitmap::t_shroud_bitmap()
	{
		init();
	}

	VA(0x0077afd0, 0x1b4)
	void t_shroud_bitmap::init()
	{
		static t_bitmap_group_cache cache("shroud");

		t_cached_ptr<t_bitmap_group> group = cache.get();

		assert(group->front().get() != NULL);

		t_bitmap_layer const& layer = *group->front();

		t_memory_bitmap<unsigned short>::init(layer.get_width(), layer.get_height());
		layer.draw_to(*this);
	}

	VA(0x0077b1a0, 0x8)
	void t_shroud_bitmap::on_pixel_masks_changed()
	{
		init();
	}

	inline t_shroud_bitmap const& get_shroud_texture()
	{
		static t_shroud_bitmap instance;

		return instance;
	}

	t_bitmap_layer const& find(t_bitmap_group const& group, char const* name)
	{
		t_bitmap_layer const* layer = group.find(name);

		assert(layer != NULL);
		return *layer;
	}

	// The frame around the map. Its corners are cut from one picture.
	class t_border_frame_layers
	{
	public:
		t_border_frame_layers();

		t_bitmap_layer const& get_bottom() const
		{
			return *m_bottom;
		}
		t_bitmap_layer const& get_bottom_left() const
		{
			return *m_corner;
		}
		t_bitmap_layer const& get_bottom_right() const
		{
			return *m_corner;
		}
		t_bitmap_layer const& get_left() const
		{
			return *m_left;
		}
		t_bitmap_layer const& get_right() const
		{
			return *m_right;
		}
		t_bitmap_layer const& get_top() const
		{
			return *m_top;
		}
		t_bitmap_layer const& get_top_left() const
		{
			return *m_corner;
		}
		t_bitmap_layer const& get_top_right() const
		{
			return *m_corner;
		}

	private:
		t_cached_ptr<t_bitmap_group> m_group;
		t_bitmap_layer const*        m_bottom;
		t_bitmap_layer const*        m_corner;
		t_bitmap_layer const*        m_left;
		t_bitmap_layer const*        m_right;
		t_bitmap_layer const*        m_top;
	};

	VA(0x0077b1b0, 0x288)
	t_border_frame_layers::t_border_frame_layers()
	{
		static t_bitmap_group_cache cache("map_frame");

		m_group = cache.get();
		m_bottom = &find(*m_group, "bottom");
		m_corner = &find(*m_group, "corner");
		m_left = &find(*m_group, "left");
		m_right = &find(*m_group, "right");
		m_top = &find(*m_group, "top");
	}

	class t_margin_texture_layers
	{
	public:
		t_margin_texture_layers();

		t_bitmap_layer const& get_bottom() const
		{
			return *m_group->front();
		}
		t_bitmap_layer const& get_top() const
		{
			return *m_group->front();
		}

	private:
		t_cached_ptr<t_bitmap_group> m_group;
	};

	t_margin_texture_layers::t_margin_texture_layers()
	{
		static t_bitmap_group_cache cache("shroud");

		m_group = cache.get();
		assert(!m_group->empty());
	}
}

namespace map_renderer_details
{
	// What all renderers of one map share.
	//
	// Evidence: the debug build proves the number and the place of the asserts in add_map_renderer
	// and remove_map_renderer, the wording is ours.
	class t_internal_map_data : public t_counted_object
	{
	public:
		t_internal_map_data(t_abstract_adventure_map const& adventure_map);

		int  add_map_renderer(t_map_renderer* map_renderer, t_counted_ptr<t_obstacle_brush_layer_map>& layer_map);
		int  get_bottom_margin_height(int level, int x) const;
		int  get_top_margin_height(int level, int x) const;
		int  remove_map_renderer(t_map_renderer* map_renderer);
		void on_visibility_changed(int team, int level, t_vector_set<t_visibility_point> const& visibility_points,
		                           t_vector_set<t_map_point_2d> const& shroud_points);

		void clear_obstacle_brush_layer_map();
		void on_adv_object_moved(int object_id);
		void on_adv_object_moved(int object_id, int level, t_vector_set<t_map_point_2d> const& points,
		                         std::map<int, int> const& height_changes);
		void on_adv_object_placed(int object_id);
		void on_adv_object_placed(int object_id, int level, t_vector_set<t_map_point_2d> const& points,
		                          std::map<int, int> const& height_changes);
		void on_adv_object_removed(t_abstract_adv_object const& object, t_level_map_point_2d const& point);
		void on_moving_adv_object(int object_id);
		void on_multiple_adv_objects_placed(t_vector_set<int> const&                           object_ids,
		                                    std::vector<t_vector_set<t_map_point_2d> > const& points,
		                                    std::map<int, int> const&                          height_changes);
		void on_multiple_adv_objects_removed();
		void on_removing_adv_object(int object_id);
		void on_removing_multiple_adv_objects(t_vector_set<int> const& object_ids);
		void on_rock_terrain_changed(int level, t_vector_set<t_map_point_2d> const& points, t_vector_set<int> const& object_ids);
		void on_terrain_changed(int level, t_vector_set<t_map_point_2d> const& points);
		void on_terrain_changed(int level, t_vector_set<t_map_point_2d> const& points, std::map<int, int> const& height_changes);
		void refresh();
		void set_num_levels(int level_count);
		void set_obstacle_brush_layer_map(t_obstacle_brush_layer_map const& layer_map);

		// The point of a column that lies nearest to the edge of the view.
		int get_bottom_margin_column_height(int level, int margin_column_num) const
		{
			assert(level >= 0 && level < m_adventure_map.get_num_levels());
			assert(margin_column_num >= 0 && margin_column_num < m_adventure_map.get_size());

			std::vector<t_map_margin_point_heights> const& point_heights = m_margin_point_heights[level];
			int                                            left_height = point_heights[margin_column_num].bottom;
			int                                            right_height = point_heights[margin_column_num + 1].bottom;

			return left_height < right_height ? left_height : right_height;
		}
		int get_bottom_margin_point_height(int level, int margin_point_num) const
		{
			assert(level >= 0 && level < m_adventure_map.get_num_levels());
			assert(margin_point_num >= 0 && margin_point_num <= m_adventure_map.get_size());
			return m_margin_point_heights[level][margin_point_num].bottom;
		}
		int get_top_margin_column_height(int level, int margin_column_num) const
		{
			assert(level >= 0 && level < m_adventure_map.get_num_levels());
			assert(margin_column_num >= 0 && margin_column_num < m_adventure_map.get_size());

			std::vector<t_map_margin_point_heights> const& point_heights = m_margin_point_heights[level];
			int                                            left_height = point_heights[margin_column_num].top;
			int                                            right_height = point_heights[margin_column_num + 1].top;

			return left_height > right_height ? left_height : right_height;
		}
		int get_top_margin_point_height(int level, int margin_point_num) const
		{
			assert(level >= 0 && level < m_adventure_map.get_num_levels());
			assert(margin_point_num >= 0 && margin_point_num <= m_adventure_map.get_size());
			return m_margin_point_heights[level][margin_point_num].top;
		}
		t_metatile_map const& get_metatile_map() const
		{
			return *m_metatile_map;
		}

	private:
		// The heights of a point of the border, above the level ground.
		struct t_map_margin_point_heights
		{
			int top;
			int bottom;
		};

		void compute_margin_point_heights();
		void on_terrain_changed_helper(int level, t_vector_set<t_map_point_2d> const& points,
		                               std::map<int, int>& top_margin_changes, std::map<int, int>& bottom_margin_changes);

		t_abstract_adventure_map const&                       m_adventure_map;
		t_vector_set<t_map_renderer*>                         m_map_renderers;
		t_owned_ptr<t_metatile_map>                           m_metatile_map;
		std::vector<std::vector<t_map_margin_point_heights> > m_margin_point_heights; // for each level
		t_counted_ptr<t_obstacle_brush_layer_map>             m_obstacle_brush_layer_map;
	}; // SIZE(t_internal_map_data, 0x34)

	VA(0x0077b460, 0x82)
	t_internal_map_data::t_internal_map_data(t_abstract_adventure_map const& adventure_map)
		: m_adventure_map(adventure_map)
	{
		set_num_levels(m_adventure_map.get_num_levels());
	}

	int t_internal_map_data::add_map_renderer(t_map_renderer* map_renderer, t_counted_ptr<t_obstacle_brush_layer_map>& layer_map)
	{
		layer_map = m_obstacle_brush_layer_map;
		assert(map_renderer != NULL);
		assert(m_map_renderers.find(map_renderer) == m_map_renderers.end());
		m_map_renderers.insert(map_renderer);
		return m_map_renderers.size();
	}

	// How far the ground reaches into the lower margin at the given place, between
	// two points of the border.
	int t_internal_map_data::get_bottom_margin_height(int level, int x) const
	{
		assert(level >= 0 && level < m_adventure_map.get_num_levels());
		assert(x >= 0 && x < m_adventure_map.get_size() * k_margin_column_width);

		int                                            column = x / k_margin_column_width;
		int                                            offset = x % k_margin_column_width;
		std::vector<t_map_margin_point_heights> const& point_heights = m_margin_point_heights[level];
		int                                            left_height = point_heights[column].bottom;
		int                                            right_height = point_heights[column + 1].bottom;
		int                                            result = 0;

		if (left_height >= right_height)
			result = (right_height - left_height) * offset / k_margin_column_width + left_height;
		else
			result = (left_height - right_height) * (k_margin_column_width - 1 - offset) / k_margin_column_width + right_height;
		return result;
	}

	int t_internal_map_data::get_top_margin_height(int level, int x) const
	{
		assert(level >= 0 && level < m_adventure_map.get_num_levels());
		assert(x >= 0 && x < m_adventure_map.get_size() * k_margin_column_width);

		int                                            column = x / k_margin_column_width;
		int                                            offset = x % k_margin_column_width;
		std::vector<t_map_margin_point_heights> const& point_heights = m_margin_point_heights[level];
		int                                            left_height = point_heights[column].top;
		int                                            right_height = point_heights[column + 1].top;
		int                                            result = 0;

		if (left_height <= right_height)
			result = (right_height - left_height) * offset / k_margin_column_width + left_height;
		else
			result = (left_height - right_height) * (k_margin_column_width - 1 - offset) / k_margin_column_width + right_height;
		return result;
	}

	int t_internal_map_data::remove_map_renderer(t_map_renderer* map_renderer)
	{
		assert(map_renderer != NULL);
		assert(m_map_renderers.find(map_renderer) != m_map_renderers.end());
		m_map_renderers.erase(map_renderer);
		return m_map_renderers.size();
	}

	// The points with even numbers are the left and right corners of the outermost tiles, which the
	// border cuts in half. The others lie in the middle of these tiles, at the mean height of the
	// upper and the lower corner. The upper border of a map with six tiles on a side:
	//
	//     point     0     1     2     3     4     5     6
	//                    /\          /\          /\
	//                  /    \      /    \      /    \
	//               +     *     +     *     +     *     +     y 0 of the map's view
	//                  \    /      \    /      \    /
	//                    \/          \/          \/
	//     vertex  (3, 0)      (2, 1)      (1, 2)      (0, 3)
	//     tile          (2, 0)      (1, 1)      (0, 2)
	//
	// The lower border is the same with (3, 3) added to each.
	VA(0x0077b5d0, 0x25f)
	void t_internal_map_data::compute_margin_point_heights()
	{
		int size = m_adventure_map.get_size();
		int half_size = size / 2;
		int level_count = m_adventure_map.get_num_levels();

		for (int level = 0; level < level_count; level++)
		{
			std::vector<t_map_margin_point_heights>& heights = m_margin_point_heights[level];
			int                                      i;
			t_map_point_2d                           point(half_size, 0);

			for (i = 0; i <= size; i += 2)
			{
				t_map_point_2d              bottom_point = point + t_map_point_2d(half_size, half_size);
				t_map_margin_point_heights& point_heights = heights[i];

				point_heights.top = m_adventure_map.get_tile_vertex(t_level_map_point_2d(point, level)).get_height();
				point_heights.bottom = m_adventure_map.get_tile_vertex(t_level_map_point_2d(bottom_point, level)).get_height();
				point += t_map_point_2d(-1, 1);
			}
			point = t_map_point_2d(half_size - 1, 0);
			for (i = 1; i < size; i += 2)
			{
				t_map_point_2d              bottom_point = point + t_map_point_2d(half_size, half_size);
				t_map_margin_point_heights& point_heights = heights[i];
				int left_height = m_adventure_map.get_tile_vertex(t_level_map_point_2d(point, level)).get_height();
				int right_height
					= m_adventure_map.get_tile_vertex(t_level_map_point_2d(point + t_map_point_2d(1, 1), level)).get_height();

				point_heights.top = (left_height + right_height) / 2;
				left_height = m_adventure_map.get_tile_vertex(t_level_map_point_2d(bottom_point, level)).get_height();
				right_height
					= m_adventure_map.get_tile_vertex(t_level_map_point_2d(bottom_point + t_map_point_2d(1, 1), level)).get_height();
				point_heights.bottom = (left_height + right_height) / 2;
				point += t_map_point_2d(-1, 1);
			}
		}
	}

	// Dead in retail (never called): only the editor calls it. Stores the new heights of the
	// border, and returns for each column of a margin how far its outermost point moved.
	//
	// Evidence: byte for byte the editor's 0x5d2400, and like the debug build in its size and
	// in each distance between its 80 calls. The names are those that fit the places in its frame.
	void t_internal_map_data::on_terrain_changed_helper(int level, t_vector_set<t_map_point_2d> const& points,
	                                                    std::map<int, int>& top_margin_changes,
	                                                    std::map<int, int>& bottom_margin_changes)
	{
		assert(level >= 0 && level < m_adventure_map.get_num_levels());

		int size = m_adventure_map.get_size();
		int half_size = size / 2;

		std::map<int, int>                           new_top_heights;
		std::map<int, int>                           new_bottom_heights;
		std::map<int, int>                           new_top_margin_changes;
		std::map<int, int>                           new_bottom_margin_changes;
		std::vector<t_map_margin_point_heights>&     heights = m_margin_point_heights[level];
		t_vector_set<t_map_point_2d>::const_iterator iterator;

		for (iterator = points.begin(); iterator != points.end(); ++iterator)
		{
			t_map_point_2d    tile_point = *iterator;
			t_map_margin_type margin = compute_tile_point_margin_type(m_adventure_map, tile_point);

			if (margin == k_map_margin_none)
				continue;

			t_quad<t_abstract_adventure_tile_vertex const&> vertices
				= m_adventure_map.get_tile_vertex_quad(t_level_map_point_2d(tile_point, level));
			int                                             left_margin_point_height = vertices.left.get_height();
			int middle_margin_point_height = (vertices.top.get_height() + vertices.bottom.get_height()) / 2;
			int right_margin_point_height = vertices.right.get_height();
			int middle_margin_point_num = half_size - tile_point.row + tile_point.column;

			assert(middle_margin_point_num > 0 && middle_margin_point_num < size);
			assert((middle_margin_point_num & 1) != 0);

			int left_margin_point_num = middle_margin_point_num - 1;
			int right_margin_point_num = middle_margin_point_num + 1;

			if (margin == k_map_margin_top)
			{
				int old_left_height = heights[left_margin_point_num].top;
				int old_middle_height = heights[middle_margin_point_num].top;
				int old_right_height = heights[right_margin_point_num].top;

				if (left_margin_point_height != old_left_height)
					new_top_heights.insert(std::make_pair(left_margin_point_num, left_margin_point_height));
				if (middle_margin_point_height != old_middle_height)
					new_top_heights.insert(std::make_pair(middle_margin_point_num, middle_margin_point_height));
				if (right_margin_point_height != old_right_height)
					new_top_heights.insert(std::make_pair(right_margin_point_num, right_margin_point_height));

				int left_column_height = left_margin_point_height > middle_margin_point_height
				    ? left_margin_point_height : middle_margin_point_height;
				int right_column_height = middle_margin_point_height > right_margin_point_height
				    ? middle_margin_point_height : right_margin_point_height;
				int old_left_column_height = old_left_height > old_middle_height ? old_left_height : old_middle_height;
				int old_right_column_height = old_middle_height > old_right_height ? old_middle_height : old_right_height;

				if (left_column_height < old_left_column_height)
					new_top_margin_changes.insert(
					    std::make_pair(left_margin_point_num, left_column_height - old_left_column_height));
				if (right_column_height < old_right_column_height)
					new_top_margin_changes.insert(
					    std::make_pair(middle_margin_point_num, right_column_height - old_right_column_height));
			}
			else
			{
				assert(margin == k_map_margin_bottom);

				int old_left_height = heights[left_margin_point_num].bottom;
				int old_middle_height = heights[middle_margin_point_num].bottom;
				int old_right_height = heights[right_margin_point_num].bottom;

				if (left_margin_point_height != old_left_height)
					new_bottom_heights.insert(std::make_pair(left_margin_point_num, left_margin_point_height));
				if (middle_margin_point_height != old_middle_height)
					new_bottom_heights.insert(std::make_pair(middle_margin_point_num, middle_margin_point_height));
				if (right_margin_point_height != old_right_height)
					new_bottom_heights.insert(std::make_pair(right_margin_point_num, right_margin_point_height));

				int left_column_height = left_margin_point_height < middle_margin_point_height
				    ? left_margin_point_height : middle_margin_point_height;
				int right_column_height = middle_margin_point_height < right_margin_point_height
				    ? middle_margin_point_height : right_margin_point_height;
				int old_left_column_height = old_left_height < old_middle_height ? old_left_height : old_middle_height;
				int old_right_column_height = old_middle_height < old_right_height ? old_middle_height : old_right_height;

				if (left_column_height > old_left_column_height)
					new_bottom_margin_changes.insert(
					    std::make_pair(left_margin_point_num, left_column_height - old_left_column_height));
				if (right_column_height > old_right_column_height)
					new_bottom_margin_changes.insert(
					    std::make_pair(middle_margin_point_num, right_column_height - old_right_column_height));
			}
		}

		for (std::map<int, int>::const_iterator height = new_top_heights.begin(); height != new_top_heights.end(); ++height)
		{
			int margin_point_num = height->first;

			assert(margin_point_num >= 0 && margin_point_num <= size);

			int new_height = height->second;

			heights[margin_point_num].top = new_height;
		}
		for (height = new_bottom_heights.begin(); height != new_bottom_heights.end(); ++height)
		{
			int margin_point_num = height->first;

			assert(margin_point_num >= 0 && margin_point_num <= size);

			int new_height = height->second;

			heights[margin_point_num].bottom = new_height;
		}
		new_top_margin_changes.swap(top_margin_changes);
		new_bottom_margin_changes.swap(bottom_margin_changes);
	}
}

using namespace map_renderer_details;

namespace
{
	class t_internal_map_data_map : public t_counted_object,
	                                public std::map<t_abstract_adventure_map const*, t_counted_ptr<t_internal_map_data> >
	{
	}; // SIZE(t_internal_map_data_map, 0x18)

	VA(0x0077b830, 0x133)
	t_counted_ptr<t_internal_map_data_map> get_internal_map_list()
	{
		DATA_AT(0x00abe620)
		static t_counted_ptr<t_internal_map_data_map> internal_map_list(new t_internal_map_data_map);

		return internal_map_list;
	}

	// Cuts off what lies outside of the destination.
	VA(0x0077bad0, 0x78)
	void clip_to_dest(t_screen_point const& dest_size, t_screen_point& dest_point, t_screen_point& source_point, t_screen_point& size)
	{
		if (dest_point.x < 0)
		{
			size.x += dest_point.x;
			source_point.x -= dest_point.x;
			dest_point.x = 0;
		}
		if (dest_point.x + size.x > dest_size.x)
			size.x = dest_size.x - dest_point.x;
		if (dest_point.y < 0)
		{
			size.y += dest_point.y;
			source_point.y -= dest_point.y;
			dest_point.y = 0;
		}
		if (dest_point.y + size.y > dest_size.y)
			size.y = dest_size.y - dest_point.y;
	}

	VA(0x0077bb50, 0x88)
	void clip(t_screen_point const& dest_size, t_screen_point const& source_size, t_screen_point& dest_point,
	          t_screen_point& source_point, t_screen_point& size)
	{
		clip_to_dest(dest_size, dest_point, source_point, size);
		if (source_point.x < 0)
		{
			size.x += source_point.x;
			dest_point.x -= source_point.x;
			source_point.x = 0;
		}
		if (source_point.x + size.x > source_size.x)
			size.x = source_size.x - source_point.x;
		if (source_point.y < 0)
		{
			size.y += source_point.y;
			dest_point.y -= source_point.y;
			source_point.y = 0;
		}
		if (source_point.y + size.y > source_size.y)
			size.y = source_size.y - source_point.y;
	}

	VA(0x0077bbe0, 0x9b)
	void clip_horizontal_source(t_screen_point const& dest_size, int source_width, t_screen_point& dest_point, int& source_x,
	                            t_screen_point& size)
	{
		if (dest_point.x < 0)
		{
			size.x += dest_point.x;
			source_x -= dest_point.x;
			dest_point.x = 0;
		}
		if (dest_point.x + size.x > dest_size.x)
			size.x = dest_size.x - dest_point.x;
		if (dest_point.y < 0)
		{
			size.y += dest_point.y;
			dest_point.y = 0;
		}
		if (dest_point.y + size.y > dest_size.y)
			size.y = dest_size.y - dest_point.y;
		if (source_x < 0)
		{
			size.x += source_x;
			dest_point.x -= source_x;
			source_x = 0;
		}
		if (source_x + size.x > source_width)
			size.x = source_width - source_x;
	}

	template <class t_pixel>
	void bit_blt(t_abstract_bitmap<t_pixel>& dest, t_screen_point dest_point, t_abstract_bitmap<t_pixel> const& src,
	             t_screen_point source_point, t_screen_point size)
	{
		assert(&src != &dest);

		clip(t_screen_point(dest.get_width(), dest.get_height()), t_screen_point(src.get_width(), src.get_height()), dest_point,
		     source_point, size);
		if (size.x <= 0 || size.y <= 0)
			return;

		int            byte_count = size.x * sizeof(t_pixel);
		t_pixel*       dest_line = dest.advance_line(dest.get_data_ptr(), dest_point.y) + dest_point.x;
		t_pixel const* source_line = src.advance_line(src.get_data_ptr(), source_point.y) + source_point.x;
		int            row;

		for (row = 0; row < size.y; row++)
		{
			memcpy(dest_line, source_line, byte_count);
			dest_line = dest.advance_line(dest_line);
			source_line = src.advance_line(source_line);
		}
	}

	// Moves what the rectangle holds by the given distance. What was there before
	// stays where nothing comes in.
	template <class t_pixel>
	void scroll(t_abstract_bitmap<t_pixel>& bitmap, t_screen_rect const& rect, t_screen_point const& distance)
	{
		t_screen_point abs_distance(distance.x >= 0 ? distance.x : -distance.x, distance.y >= 0 ? distance.y : -distance.y);
		t_screen_rect  visible_rect = intersection(rect, t_screen_rect(0, 0, bitmap.get_width(), bitmap.get_height()));
		t_screen_point size = visible_rect.size() - abs_distance;

		if (size.x <= 0 || size.y <= 0)
			return;

		t_pixel*       dest_line;
		t_pixel const* source_line;
		int            source_x;
		int            source_y;
		int            dest_x;
		int            dest_y;

		if (distance.x >= 0)
		{
			source_x = visible_rect.left;
			dest_x = visible_rect.right - size.x;
		}
		else
		{
			source_x = visible_rect.right - size.x;
			dest_x = visible_rect.left;
		}

		int byte_count = size.x * sizeof(t_pixel);

		if (distance.y > 0)
		{
			source_y = visible_rect.top;
			dest_y = visible_rect.bottom - size.y;
			dest_line = bitmap.advance_line(bitmap.get_data_ptr(), dest_y + size.y) + dest_x;
			source_line = bitmap.advance_line(bitmap.get_data_ptr(), source_y + size.y) + source_x;

			for (int row = 0; row < size.y; row++)
			{
				dest_line = bitmap.advance_line(dest_line, -1);
				source_line = bitmap.advance_line(source_line, -1);
				memcpy(dest_line, source_line, byte_count);
			}
		}
		else if (distance.y < 0)
		{
			source_y = visible_rect.bottom - size.y;
			dest_y = visible_rect.top;
			dest_line = bitmap.advance_line(bitmap.get_data_ptr(), dest_y) + dest_x;
			source_line = bitmap.advance_line(bitmap.get_data_ptr(), source_y) + source_x;

			for (int row = 0; row < size.y; row++)
			{
				memcpy(dest_line, source_line, byte_count);
				dest_line = bitmap.advance_line(dest_line);
				source_line = bitmap.advance_line(source_line);
			}
		}
		else
		{
			source_y = visible_rect.top;
			dest_y = visible_rect.top;
			dest_line = bitmap.advance_line(bitmap.get_data_ptr(), dest_y) + dest_x;
			source_line = bitmap.advance_line(bitmap.get_data_ptr(), source_y) + source_x;

			if (size.x * 2 > visible_rect.width())
			{
				for (int row = 0; row < size.y; row++)
				{
					memmove(dest_line, source_line, byte_count);
					dest_line = bitmap.advance_line(dest_line);
					source_line = bitmap.advance_line(source_line);
				}
			}
			else
			{
				for (int row = 0; row < size.y; row++)
				{
					memcpy(dest_line, source_line, byte_count);
					dest_line = bitmap.advance_line(dest_line);
					source_line = bitmap.advance_line(source_line);
				}
			}
		}
	}

	// Lays the texture of the darkness over the picture, as densely as the mask
	// says. The texture repeats.
	VA(0x0077bc80, 0x250)
	void bit_blt_shroud_with_mask(t_abstract_bitmap<unsigned short>& dest, t_screen_point dest_point,
	                              t_abstract_bitmap<unsigned short> const& source, t_screen_point source_point,
	                              t_abstract_bitmap<unsigned char> const& mask, t_screen_point mask_point, t_screen_point size)
	{
		assert(&source != &dest); // the debug build has an assertion here; its condition is ours, after bit_blt()
		// mask_point does not move with the others, so the area has to lie in the destination.
		clip_to_dest(t_screen_point(dest.get_width(), dest.get_height()), dest_point, source_point, size);

		int source_width = source.get_width();
		int source_height = source.get_height();

		if (source_point.x >= 0)
			source_point.x %= source_width;
		else
			source_point.x = source_width - (-source_point.x - 1) % source_width - 1;
		if (source_point.y >= 0)
			source_point.y %= source_height;
		else
			source_point.y = source_height - (-source_point.y - 1) % source_height - 1;
		if (size.x <= 0 || size.y <= 0)
			return;

		unsigned short*       dest_line = dest.advance_line(dest.get_data_ptr(), dest_point.y) + dest_point.x;
		unsigned short const* source_line = source.advance_line(source.get_data_ptr(), source_point.y) + source_point.x;
		unsigned char const*  mask_line = mask.advance_line(mask.get_data_ptr(), mask_point.y) + mask_point.x;
		int                   source_y = source_point.y;

		for (int row = 0; row < size.y; row++)
		{
			unsigned short*       dest_ptr = dest_line;
			unsigned short const* source_ptr = source_line;
			unsigned char const*  mask_ptr = mask_line;
			int                   source_x = source_point.x;

			for (int column = 0; column < size.x; column++)
			{
				*dest_ptr = alpha_blend16(*dest_ptr, *source_ptr++, *mask_ptr++);
				dest_ptr++;
				if (++source_x >= source_width)
				{
					source_ptr -= source_width;
					source_x = 0;
				}
			}
			if (++source_y >= source_height)
			{
				source_y = 0;
				source_line = source.get_data_ptr() + source_point.x;
			}
			else
				source_line = source.advance_line(source_line);
			dest_line = dest.advance_line(dest_line);
			mask_line = mask.advance_line(mask_line);
		}
	}

	struct t_bitmap_layer_draw_to_func
	{
		void operator()(t_bitmap_layer const& layer, t_screen_rect const& rect, t_abstract_bitmap<unsigned short>& dest,
		                t_screen_point const& dest_point) const
		{
			layer.draw_to(rect, dest, dest_point);
		}
	};

	// Fills an area with a picture that repeats.
	template <class t_source, class t_func>
	void wrap_draw_helper(t_abstract_bitmap<unsigned short>& dest, t_screen_point dest_point, t_source const& source,
	                      t_screen_point source_point, t_screen_point size, t_func func)
	{
		assert(source.get_rect().left == 0);
		assert(source.get_rect().top == 0);

		t_screen_point source_size(source.get_width(), source.get_height());

		assert(source_size.x > 0);
		assert(source_size.y > 0);
		if (source_point.x >= 0)
			source_point.x %= source_size.x;
		else
			source_point.x = source_size.x - (-source_point.x - 1) % source_size.x - 1;
		if (source_point.y >= 0)
			source_point.y %= source_size.y;
		else
			source_point.y = source_size.y - (-source_point.y - 1) % source_size.y - 1;

		while (true)
		{
			int height = size.y;

			if (height > source_size.y - source_point.y)
				height = source_size.y - source_point.y;

			int source_x = source_point.x;
			int dest_x = dest_point.x;
			int width_left = size.x;

			while (true)
			{
				int width = width_left;

				if (width > source_size.x - source_x)
					width = source_size.x - source_x;
				func(source, t_screen_rect(t_screen_point(source_x, source_point.y), t_screen_point(width, height)), dest,
				     t_screen_point(dest_x, dest_point.y));
				width_left -= width;
				if (width_left <= 0)
					break;
				dest_x += width;
				source_x = 0;
			}
			size.y -= height;
			if (size.y <= 0)
				break;
			dest_point.y += height;
			source_point.y = 0;
		}
	}

	inline void wrap_draw(t_abstract_bitmap<unsigned short>& dest, t_screen_point const& dest_point, t_bitmap_layer const& layer,
	               t_screen_point const& source_point, t_screen_point const& size)
	{
		wrap_draw_helper(dest, dest_point, layer, source_point, size, t_bitmap_layer_draw_to_func());
	}

	// Fills the triangle on one side of a diagonal of the rectangle. The four functions are named
	// after the corner that the triangle fills. Each fills the quarter in the corner and calls
	// itself for the two smaller triangles beside it. The coordinates double with each step, so
	// that nothing is lost when an odd size is halved.
	//
	//      +-----+----/      A: the quarter that is filled here
	//      |     |C /        B, C: the triangles for the next steps
	//      |  A  | /
	//      +-----+/
	//      |  B /
	//      | /
	//      +/
	//
	VA(0x0077bed0, 0x2e0)
	void wrap_draw_top_left_helper(t_abstract_bitmap<unsigned short>& dest, t_screen_rect const& dest_rect,
	                               t_bitmap_layer const& layer, t_screen_point const& offset, t_screen_rect const& clip_rect, int shift)
	{
		t_screen_rect rect = dest_rect >> shift;

		if (rect.width() <= 0 || rect.height() <= 0 || !intersect(clip_rect, rect))
			return;

		int           x_sum = dest_rect.left + dest_rect.right;
		int           y_sum = dest_rect.top + dest_rect.bottom;
		t_screen_rect draw_rect(rect.left, rect.top, x_sum >> (shift + 1), y_sum >> (shift + 1));

		if (intersect(draw_rect, clip_rect))
		{
			t_screen_rect  visible_rect = intersection(draw_rect, clip_rect);
			t_screen_point source_point = (offset >> shift) + (visible_rect.top_left() - draw_rect.top_left());

			wrap_draw(dest, visible_rect.top_left(), layer, source_point, visible_rect.size());
		}
		draw_rect.left = dest_rect.left << 1;
		draw_rect.top = y_sum;
		draw_rect.right = x_sum;
		draw_rect.bottom = dest_rect.bottom << 1;
		wrap_draw_top_left_helper(dest, draw_rect, layer, (offset << 1) + t_screen_point(0, dest_rect.height()), clip_rect, shift + 1);
		draw_rect.left = x_sum;
		draw_rect.top = dest_rect.top << 1;
		draw_rect.right = dest_rect.right << 1;
		draw_rect.bottom = y_sum;
		wrap_draw_top_left_helper(dest, draw_rect, layer, (offset << 1) + t_screen_point(dest_rect.width(), 0), clip_rect, shift + 1);
	}

	void wrap_draw_top_left(t_abstract_bitmap<unsigned short>& dest, t_screen_rect const& dest_rect, t_bitmap_layer const& layer,
	                        t_screen_point const& offset, t_screen_rect const& clip_rect)
	{
		wrap_draw_top_left_helper(dest, dest_rect, layer, offset, clip_rect, 0);
	}

	VA(0x0077c1e0, 0x28b)
	void wrap_draw_top_right_helper(t_abstract_bitmap<unsigned short>& dest, t_screen_rect const& dest_rect,
	                                t_bitmap_layer const& layer, t_screen_point const& offset, t_screen_rect const& clip_rect,
	                                int shift)
	{
		t_screen_rect rect = dest_rect >> shift;

		if (rect.width() <= 0 || rect.height() <= 0 || !intersect(clip_rect, rect))
			return;

		int           x_sum = dest_rect.left + dest_rect.right;
		int           y_sum = dest_rect.top + dest_rect.bottom;
		t_screen_rect draw_rect(x_sum >> (shift + 1), rect.top, rect.right, y_sum >> (shift + 1));

		if (intersect(draw_rect, clip_rect))
		{
			t_screen_rect  visible_rect = intersection(draw_rect, clip_rect);
			t_screen_point source_point = (offset >> shift) + (visible_rect.top_left() - draw_rect.top_left());

			wrap_draw(dest, visible_rect.top_left(), layer, source_point, visible_rect.size());
		}
		draw_rect.left = x_sum;
		draw_rect.top = y_sum;
		draw_rect.right = dest_rect.right << 1;
		draw_rect.bottom = dest_rect.bottom << 1;
		wrap_draw_top_right_helper(dest, draw_rect, layer, (offset << 1) + dest_rect.size(), clip_rect, shift + 1);
		draw_rect.left = dest_rect.left << 1;
		draw_rect.top = dest_rect.top << 1;
		draw_rect.right = x_sum;
		draw_rect.bottom = y_sum;
		wrap_draw_top_right_helper(dest, draw_rect, layer, offset << 1, clip_rect, shift + 1);
	}

	void wrap_draw_top_right(t_abstract_bitmap<unsigned short>& dest, t_screen_rect const& dest_rect, t_bitmap_layer const& layer,
	                         t_screen_point const& offset, t_screen_rect const& clip_rect)
	{
		wrap_draw_top_right_helper(dest, dest_rect, layer, offset, clip_rect, 0);
	}

	VA(0x0077c470, 0x28d)
	void wrap_draw_bottom_left_helper(t_abstract_bitmap<unsigned short>& dest, t_screen_rect const& dest_rect,
	                                  t_bitmap_layer const& layer, t_screen_point const& offset, t_screen_rect const& clip_rect,
	                                  int shift)
	{
		t_screen_rect rect = dest_rect >> shift;

		if (rect.width() <= 0 || rect.height() <= 0 || !intersect(clip_rect, rect))
			return;

		int           x_sum = dest_rect.left + dest_rect.right;
		int           y_sum = dest_rect.top + dest_rect.bottom;
		t_screen_rect draw_rect(rect.left, y_sum >> (shift + 1), x_sum >> (shift + 1), rect.bottom);

		if (intersect(draw_rect, clip_rect))
		{
			t_screen_rect  visible_rect = intersection(draw_rect, clip_rect);
			t_screen_point source_point = (offset >> shift) + (visible_rect.top_left() - draw_rect.top_left());

			wrap_draw(dest, visible_rect.top_left(), layer, source_point, visible_rect.size());
		}
		draw_rect.left = dest_rect.left << 1;
		draw_rect.top = dest_rect.top << 1;
		draw_rect.right = x_sum;
		draw_rect.bottom = y_sum;
		wrap_draw_bottom_left_helper(dest, draw_rect, layer, offset << 1, clip_rect, shift + 1);
		draw_rect.left = x_sum;
		draw_rect.top = y_sum;
		draw_rect.right = dest_rect.right << 1;
		draw_rect.bottom = dest_rect.bottom << 1;
		wrap_draw_bottom_left_helper(dest, draw_rect, layer, (offset << 1) + dest_rect.size(), clip_rect, shift + 1);
	}

	void wrap_draw_bottom_left(t_abstract_bitmap<unsigned short>& dest, t_screen_rect const& dest_rect,
	                           t_bitmap_layer const& layer, t_screen_point const& offset, t_screen_rect const& clip_rect)
	{
		wrap_draw_bottom_left_helper(dest, dest_rect, layer, offset, clip_rect, 0);
	}

	VA(0x0077c700, 0x2ec)
	void wrap_draw_bottom_right_helper(t_abstract_bitmap<unsigned short>& dest, t_screen_rect const& dest_rect,
	                                   t_bitmap_layer const& layer, t_screen_point const& offset, t_screen_rect const& clip_rect,
	                                   int shift)
	{
		t_screen_rect rect = dest_rect >> shift;

		if (rect.width() <= 0 || rect.height() <= 0 || !intersect(clip_rect, rect))
			return;

		int           x_sum = dest_rect.left + dest_rect.right;
		int           y_sum = dest_rect.top + dest_rect.bottom;
		t_screen_rect draw_rect(x_sum >> (shift + 1), y_sum >> (shift + 1), rect.right, rect.bottom);

		if (intersect(draw_rect, clip_rect))
		{
			t_screen_rect  visible_rect = intersection(draw_rect, clip_rect);
			t_screen_point source_point = (offset >> shift) + (visible_rect.top_left() - draw_rect.top_left());

			wrap_draw(dest, visible_rect.top_left(), layer, source_point, visible_rect.size());
		}
		draw_rect.left = x_sum;
		draw_rect.top = dest_rect.top << 1;
		draw_rect.right = dest_rect.right << 1;
		draw_rect.bottom = y_sum;
		wrap_draw_bottom_right_helper(dest, draw_rect, layer, (offset << 1) + t_screen_point(dest_rect.width(), 0), clip_rect, shift + 1);
		draw_rect.left = dest_rect.left << 1;
		draw_rect.top = y_sum;
		draw_rect.right = x_sum;
		draw_rect.bottom = dest_rect.bottom << 1;
		wrap_draw_bottom_right_helper(dest, draw_rect, layer, (offset << 1) + t_screen_point(0, dest_rect.height()), clip_rect, shift + 1);
	}

	void wrap_draw_bottom_right(t_abstract_bitmap<unsigned short>& dest, t_screen_rect const& dest_rect,
	                            t_bitmap_layer const& layer, t_screen_point const& offset, t_screen_rect const& clip_rect)
	{
		wrap_draw_bottom_right_helper(dest, dest_rect, layer, offset, clip_rect, 0);
	}
}

namespace
{
	// What the picture of the passable tiles shows. The edges belong to triggers that are
	// only set off from one side.
	struct t_tile_passability_info
	{
		bool is_water;
		bool is_impassable;
		bool top_left_edge_trigger;
		bool top_right_edge_trigger;
		bool bottom_left_edge_trigger;
		bool bottom_right_edge_trigger;
	};

	// The upper edges of a tile are its own. The lower ones are the upper edges
	// of the two tiles below:
	//
	//           /\
	//          /  \          tile (row, column)
	//         /\  /\
	//        /  \/  \        (row + 1, column) and (row, column + 1)
	//        \  /\  /
	//         \/  \/
	//
	// Dead in retail (never reached): only the editor shows what can be passed.
	VA(0x0077c9f0, 0x227)
	void compute_tile_passability_info(t_abstract_adventure_map const& adventure_map, t_level_map_point_2d const& point,
	                                   t_tile_passability_info& info)
	{
		DATA_AT(0x00abe618)
		static int const installed_expansion = get_installed_expansion();

		info.is_impassable = false;
		info.top_left_edge_trigger = false;
		info.top_right_edge_trigger = false;
		info.bottom_left_edge_trigger = false;
		info.bottom_right_edge_trigger = false;

		t_abstract_adventure_tile const& tile = adventure_map.get_tile(point);

		info.is_water = installed_expansion >= k_winds_of_war && !tile.is_land();
		if (tile.get_terrain() == k_terrain_lava)
			info.is_impassable = true;

		int object_count = tile.get_intersecting_object_count();

		for (int i = 0; i < object_count; i++)
		{
			int                object_id = tile.get_intersecting_object_id(i);
			t_footprint const& footprint = adventure_map.get_object(object_id).get_footprint();
			t_map_point_2d     cell = point - adventure_map.get_object_pos(object_id);
			bool               is_impassable = footprint.is_cell_impassable(cell);

			if (is_impassable)
			{
				info.top_left_edge_trigger = false;
				info.top_right_edge_trigger = false;
				info.bottom_left_edge_trigger = false;
				info.bottom_right_edge_trigger = false;
			}
			if (!info.is_impassable)
			{
				info.top_left_edge_trigger = info.top_left_edge_trigger || footprint.is_left_edge_trigger(cell);
				info.top_right_edge_trigger = info.top_right_edge_trigger || footprint.is_right_edge_trigger(cell);
				cell.row++;
				info.bottom_left_edge_trigger = info.bottom_left_edge_trigger || footprint.is_right_edge_trigger(cell);
				cell.row--;
				cell.column++;
				info.bottom_right_edge_trigger = info.bottom_right_edge_trigger || footprint.is_left_edge_trigger(cell);
			}
			info.is_impassable = info.is_impassable || is_impassable;
		}
	}

	enum t_passability_color
	{
		k_passability_color_none,
		k_passability_color_impassable,
		k_passability_color_trigger,
		k_passability_color_water
	};

	DATA_AT(0x00abe616)
	unsigned short g_impassable_color;
	DATA_AT(0x00abe614)
	unsigned short g_trigger_color;
	DATA_AT(0x00abe612)
	unsigned short g_water_color;

	class t_passability_color_maintainer : public t_pixel_mask_viewer
	{
	public:
		t_passability_color_maintainer()
		{
			update_passability_colors();
		}

		virtual void on_pixel_masks_changed();

	private:
		void update_passability_colors();
	};

	VA(0x0077cc20, 0x90)
	void t_passability_color_maintainer::on_pixel_masks_changed()
	{
		update_passability_colors();
	}

	void t_passability_color_maintainer::update_passability_colors()
	{
		g_impassable_color = convert_to_16_bit(255, 0, 0);
		g_trigger_color = convert_to_16_bit(255, 255, 0);
		g_water_color = convert_to_16_bit(0, 0, 255);
	}

	inline unsigned short get_passability_color(t_passability_color color)
	{
		switch (color)
		{
		case k_passability_color_impassable:
			return g_impassable_color;
		case k_passability_color_trigger:
			return g_trigger_color;
		case k_passability_color_water:
			return g_water_color;
		default:
			return k_black;
		}
	}

	// Red where nobody can go, blue on water, and yellow in each quarter whose edge sets off a
	// trigger. Quarters of one color are drawn together where they make a half or the whole tile.
	//
	// Dead in retail (never reached): only the editor shows what can be passed.
	VA(0x0077ccb0, 0x382)
	void draw_tile_passability(t_abstract_adventure_map const& adventure_map, t_level_map_point_2d const& point,
	                           t_abstract_bitmap<unsigned short>& dest, t_screen_point const& pos, t_screen_rect const& clip_rect)
	{
		DATA_AT(0x00abe60c)
		static t_passability_color_maintainer color_maintainer;

		t_tile_passability_info info;

		compute_tile_passability_info(adventure_map, point, info);

		t_passability_color color = info.is_impassable ? k_passability_color_impassable
		                          : info.is_water      ? k_passability_color_water
		                                               : k_passability_color_none;
		t_passability_color top_left_color = info.top_left_edge_trigger ? k_passability_color_trigger : color;
		t_passability_color top_right_color = info.top_right_edge_trigger ? k_passability_color_trigger : color;
		t_passability_color bottom_left_color = info.bottom_left_edge_trigger ? k_passability_color_trigger : color;
		t_passability_color bottom_right_color = info.bottom_right_edge_trigger ? k_passability_color_trigger : color;

		if (top_left_color == k_passability_color_none && top_right_color == k_passability_color_none
		    && bottom_left_color == k_passability_color_none && bottom_right_color == k_passability_color_none)
			return;

		t_quad<t_abstract_adventure_tile_vertex const&> vertices = adventure_map.get_tile_vertex_quad(point);
		t_quad<int> heights(vertices.left.get_height(), vertices.top.get_height(), vertices.right.get_height(),
		                    vertices.bottom.get_height());

		if (top_right_color == top_left_color && bottom_left_color == top_left_color && bottom_right_color == top_left_color)
		{
			assert(top_left_color != k_passability_color_none);
			shade_adventure_tile(get_passability_color(top_left_color), dest, pos, clip_rect, heights);
			return;
		}
		if (top_left_color == bottom_left_color)
		{
			if (top_left_color != k_passability_color_none)
				shade_adventure_tile_half(get_passability_color(top_left_color), dest, pos, clip_rect, heights, true);
		}
		else
		{
			if (top_left_color != k_passability_color_none)
				shade_adventure_tile_quarter(get_passability_color(top_left_color), dest, pos, clip_rect, heights, true, true);
			if (bottom_left_color != k_passability_color_none)
				shade_adventure_tile_quarter(get_passability_color(bottom_left_color), dest, pos, clip_rect, heights, true, false);
		}
		if (top_right_color == bottom_right_color)
		{
			if (top_right_color != k_passability_color_none)
				shade_adventure_tile_half(get_passability_color(top_right_color), dest, pos, clip_rect, heights, false);
		}
		else
		{
			if (top_right_color != k_passability_color_none)
				shade_adventure_tile_quarter(get_passability_color(top_right_color), dest, pos, clip_rect, heights, false, true);
			if (bottom_right_color != k_passability_color_none)
				shade_adventure_tile_quarter(get_passability_color(bottom_right_color), dest, pos, clip_rect, heights, false, false);
		}
	}

	// Lays the color of the obstacle brush's layer over the tile. Of a tile at the border only the
	// half that does not lie in the margin is drawn.
	//
	// Dead in retail (never reached): only the campaign editor shows an obstacle brush.
	VA(0x0077d120, 0x1ae)
	void draw_tile_color(t_abstract_adventure_map const& adventure_map, t_obstacle_brush_layer_map const& layer_map,
	                     std::vector<unsigned short> const& colors, t_level_map_point_2d const& point,
	                     t_abstract_bitmap<unsigned short>& dest, t_screen_point const& pos, t_screen_rect const& clip_rect)
	{
		int color = layer_map.get_layers().get(point);

		if (color < 0)
			return;

		t_quad<t_abstract_adventure_tile_vertex const&> vertices = adventure_map.get_tile_vertex_quad(point);
		t_quad<int> heights(vertices.left.get_height(), vertices.top.get_height(), vertices.right.get_height(),
		                    vertices.bottom.get_height());

		switch (compute_tile_point_margin_type(adventure_map, point))
		{
		case k_map_margin_none:
			shade_adventure_tile(colors[color], dest, pos, clip_rect, heights);
			break;
		case k_map_margin_top:
			shade_adventure_tile_quarter(colors[color], dest, pos, clip_rect, heights, false, false);
			shade_adventure_tile_quarter(colors[color], dest, pos, clip_rect, heights, true, false);
			break;
		case k_map_margin_bottom:
			shade_adventure_tile_quarter(colors[color], dest, pos, clip_rect, heights, false, true);
			shade_adventure_tile_quarter(colors[color], dest, pos, clip_rect, heights, true, true);
			break;
		}
	}

	// The opacity of the darkness: full where the team has never been, half where
	// it does not look now.
	inline unsigned char get_visibility_alpha(t_tile_visibility visibility)
	{
		DATA_AT(0x0098be48)
		static unsigned char const k_visibility_alphas[k_tile_visibility_count] = {k_opaque_alpha, 8, 0};

		assert(visibility >= 0 && visibility < k_tile_visibility_count);
		return k_visibility_alphas[visibility];
	}

	VA(0x0077d2d0, 0x469)
	void draw_tile_shroud_mask(t_abstract_adventure_map const& adventure_map, int team, t_level_map_point_2d const& point,
	                           t_quad<int> const& heights, t_abstract_bitmap<unsigned char>& dest, t_screen_point const& pos,
	                           t_screen_rect const& clip_rect)
	{
		t_abstract_adventure_tile const& tile = adventure_map.get_tile(point);
		unsigned char                    alpha = get_visibility_alpha(tile.get_visibility(team));
		t_shroud_transition_map const*   shroud_transition_map = adventure_map.get_shroud_transition_map_ptr(team);

		if (shroud_transition_map != NULL)
		{
			std::vector<t_shroud_transition> const& transitions = shroud_transition_map->get_transitions(point);

			if (transitions.empty())
			{
				fill_adventure_tile(alpha, dest, pos, clip_rect, heights);
				return;
			}

			std::vector<t_shroud_transition>::const_iterator iterator = transitions.begin();
			t_shroud_transition const&                       first_transition = *iterator;
			unsigned char            first_alpha = get_visibility_alpha(first_transition.get_visibility());
			t_transition_mask const& first_mask = g_transition_masks[first_transition.get_mask_set()][first_transition.get_id()];

			fill_adventure_tile_alpha_mask(first_alpha, alpha, dest, pos, clip_rect, heights, first_mask);

			std::vector<t_shroud_transition>::const_iterator end = transitions.end();

			for (++iterator; iterator != end; ++iterator)
			{
				t_shroud_transition const& transition = *iterator;
				unsigned char              transition_alpha = get_visibility_alpha(transition.get_visibility());
				t_transition_mask const&   mask = g_transition_masks[transition.get_mask_set()][transition.get_id()];

				compose_adventure_tile_alpha_mask(transition_alpha, dest, pos, clip_rect, heights, mask);
			}
		}
		else
			fill_adventure_tile(alpha, dest, pos, clip_rect, heights);
	}

	void draw_tile_shroud_mask(t_abstract_adventure_map const& adventure_map, int team, t_level_map_point_2d const& point,
	                           t_abstract_bitmap<unsigned char>& dest, t_screen_point const& pos, t_screen_rect const& clip_rect)
	{
		t_quad<t_abstract_adventure_tile_vertex const&> vertices = adventure_map.get_tile_vertex_quad(point);
		t_quad<int> heights(vertices.left.get_height(), vertices.top.get_height(), vertices.right.get_height(),
		                    vertices.bottom.get_height());

		draw_tile_shroud_mask(adventure_map, team, point, heights, dest, pos, clip_rect);
	}

	// One line of pixels.
	template <class t_pixel>
	class t_bitmap_1d : private t_uncopyable
	{
	public:
		t_bitmap_1d(int size);

		t_pixel*       get_data_ptr();
		t_pixel const* get_data_ptr() const;
		int            get_size() const;
		void           init(int size);

	private:
		t_owned_array<t_pixel> m_data_ptr;
		int                    m_size;
	};

	template <class t_pixel>
	inline t_bitmap_1d<t_pixel>::t_bitmap_1d(int size)
	{
		init(size);
	}

	template <class t_pixel>
	inline t_pixel const* t_bitmap_1d<t_pixel>::get_data_ptr() const
	{
		return m_data_ptr.get();
	}

	template <class t_pixel>
	inline t_pixel* t_bitmap_1d<t_pixel>::get_data_ptr()
	{
		return m_data_ptr.get();
	}

	template <class t_pixel>
	inline int t_bitmap_1d<t_pixel>::get_size() const
	{
		return m_size;
	}

	template <class t_pixel>
	void t_bitmap_1d<t_pixel>::init(int size)
	{
		assert(size >= 0);
		m_data_ptr.reset(new t_pixel[size]);
		m_size = size;
	}

	// Copies a line into each row of a rectangle.
	template <class t_pixel>
	void bit_blt_horizontal_source(t_abstract_bitmap<t_pixel>& dest, t_screen_point dest_point, t_bitmap_1d<t_pixel> const& source,
	                               int source_x, t_screen_point size)
	{
		clip_horizontal_source(t_screen_point(dest.get_width(), dest.get_height()), source.get_size(), dest_point, source_x, size);
		if (size.x <= 0 || size.y <= 0)
			return;

		int            byte_count = size.x * sizeof(t_pixel);
		t_pixel*       dest_line = dest.advance_line(dest.get_data_ptr(), dest_point.y) + dest_point.x;
		t_pixel const* source_line = source.get_data_ptr() + source_x;

		for (int row = 0; row < size.y; row++)
		{
			memcpy(dest_line, source_line, byte_count);
			dest_line = dest.advance_line(dest_line);
		}
	}

	// The same for the triangles of wrap_draw_top_left_helper and the three others.
	template <class t_pixel>
	void bit_blt_horizontal_source_top_left_helper(t_abstract_bitmap<t_pixel>& dest, t_screen_rect const& dest_rect,
	                                               t_bitmap_1d<t_pixel> const& source, int source_x, t_screen_rect const& clip_rect,
	                                               int shift)
	{
		t_screen_rect rect = dest_rect >> shift;

		if (rect.width() <= 0 || rect.height() <= 0 || !intersect(clip_rect, rect))
			return;

		int           x_sum = dest_rect.left + dest_rect.right;
		int           y_sum = dest_rect.top + dest_rect.bottom;
		t_screen_rect draw_rect(rect.left, rect.top, x_sum >> (shift + 1), y_sum >> (shift + 1));

		if (intersect(draw_rect, clip_rect))
		{
			t_screen_rect visible_rect = intersection(draw_rect, clip_rect);
			int           visible_source_x = (source_x >> shift) + (visible_rect.left - draw_rect.left);

			bit_blt_horizontal_source(dest, visible_rect.top_left(), source, visible_source_x, visible_rect.size());
		}
		draw_rect.left = x_sum;
		draw_rect.top = dest_rect.top << 1;
		draw_rect.right = dest_rect.right << 1;
		draw_rect.bottom = y_sum;
		bit_blt_horizontal_source_top_left_helper(dest, draw_rect, source, (source_x << 1) + dest_rect.width(), clip_rect, shift + 1);
		draw_rect.left = dest_rect.left << 1;
		draw_rect.top = y_sum;
		draw_rect.right = x_sum;
		draw_rect.bottom = dest_rect.bottom << 1;
		bit_blt_horizontal_source_top_left_helper(dest, draw_rect, source, source_x << 1, clip_rect, shift + 1);
	}

	template <class t_pixel>
	void bit_blt_horizontal_source_top_left(t_abstract_bitmap<t_pixel>& dest, t_screen_rect const& dest_rect,
	                                        t_bitmap_1d<t_pixel> const& source, int source_x, t_screen_rect const& clip_rect)
	{
		bit_blt_horizontal_source_top_left_helper(dest, dest_rect, source, source_x, clip_rect, 0);
	}

	template <class t_pixel>
	void bit_blt_horizontal_source_top_right_helper(t_abstract_bitmap<t_pixel>& dest, t_screen_rect const& dest_rect,
	                                                t_bitmap_1d<t_pixel> const& source, int source_x, t_screen_rect const& clip_rect,
	                                                int shift)
	{
		t_screen_rect rect = dest_rect >> shift;

		if (rect.width() <= 0 || rect.height() <= 0 || !intersect(clip_rect, rect))
			return;

		int           x_sum = dest_rect.left + dest_rect.right;
		int           y_sum = dest_rect.top + dest_rect.bottom;
		t_screen_rect draw_rect(x_sum >> (shift + 1), rect.top, rect.right, y_sum >> (shift + 1));

		if (intersect(draw_rect, clip_rect))
		{
			t_screen_rect visible_rect = intersection(draw_rect, clip_rect);
			int           visible_source_x = ((source_x + (dest_rect.width() >> 1)) >> shift) + (visible_rect.left - draw_rect.left);

			bit_blt_horizontal_source(dest, visible_rect.top_left(), source, visible_source_x, visible_rect.size());
		}
		draw_rect.left = dest_rect.left << 1;
		draw_rect.top = dest_rect.top << 1;
		draw_rect.right = x_sum;
		draw_rect.bottom = y_sum;
		bit_blt_horizontal_source_top_right_helper(dest, draw_rect, source, source_x << 1, clip_rect, shift + 1);
		draw_rect.left = x_sum;
		draw_rect.top = y_sum;
		draw_rect.right = dest_rect.right << 1;
		draw_rect.bottom = dest_rect.bottom << 1;
		bit_blt_horizontal_source_top_right_helper(dest, draw_rect, source, (source_x << 1) + dest_rect.width(), clip_rect, shift + 1);
	}

	template <class t_pixel>
	void bit_blt_horizontal_source_top_right(t_abstract_bitmap<t_pixel>& dest, t_screen_rect const& dest_rect,
	                                         t_bitmap_1d<t_pixel> const& source, int source_x, t_screen_rect const& clip_rect)
	{
		bit_blt_horizontal_source_top_right_helper(dest, dest_rect, source, source_x, clip_rect, 0);
	}

	template <class t_pixel>
	void bit_blt_horizontal_source_bottom_left_helper(t_abstract_bitmap<t_pixel>& dest, t_screen_rect const& dest_rect,
	                                                  t_bitmap_1d<t_pixel> const& source, int source_x, t_screen_rect const& clip_rect,
	                                                  int shift)
	{
		t_screen_rect rect = dest_rect >> shift;

		if (rect.width() <= 0 || rect.height() <= 0 || !intersect(clip_rect, rect))
			return;

		int           x_sum = dest_rect.left + dest_rect.right;
		int           y_sum = dest_rect.top + dest_rect.bottom;
		t_screen_rect draw_rect(rect.left, y_sum >> (shift + 1), x_sum >> (shift + 1), rect.bottom);

		if (intersect(draw_rect, clip_rect))
		{
			t_screen_rect visible_rect = intersection(draw_rect, clip_rect);
			int           visible_source_x = (source_x >> shift) + (visible_rect.left - draw_rect.left);

			bit_blt_horizontal_source(dest, visible_rect.top_left(), source, visible_source_x, visible_rect.size());
		}
		draw_rect.left = dest_rect.left << 1;
		draw_rect.top = dest_rect.top << 1;
		draw_rect.right = x_sum;
		draw_rect.bottom = y_sum;
		bit_blt_horizontal_source_bottom_left_helper(dest, draw_rect, source, source_x << 1, clip_rect, shift + 1);
		draw_rect.left = x_sum;
		draw_rect.top = y_sum;
		draw_rect.right = dest_rect.right << 1;
		draw_rect.bottom = dest_rect.bottom << 1;
		bit_blt_horizontal_source_bottom_left_helper(dest, draw_rect, source, (source_x << 1) + dest_rect.width(), clip_rect, shift + 1);
	}

	template <class t_pixel>
	void bit_blt_horizontal_source_bottom_left(t_abstract_bitmap<t_pixel>& dest, t_screen_rect const& dest_rect,
	                                           t_bitmap_1d<t_pixel> const& source, int source_x, t_screen_rect const& clip_rect)
	{
		bit_blt_horizontal_source_bottom_left_helper(dest, dest_rect, source, source_x, clip_rect, 0);
	}

	template <class t_pixel>
	void bit_blt_horizontal_source_bottom_right_helper(t_abstract_bitmap<t_pixel>& dest, t_screen_rect const& dest_rect,
	                                                   t_bitmap_1d<t_pixel> const& source, int source_x, t_screen_rect const& clip_rect,
	                                                   int shift)
	{
		t_screen_rect rect = dest_rect >> shift;

		if (rect.width() <= 0 || rect.height() <= 0 || !intersect(clip_rect, rect))
			return;

		int           x_sum = dest_rect.left + dest_rect.right;
		int           y_sum = dest_rect.top + dest_rect.bottom;
		t_screen_rect draw_rect(x_sum >> (shift + 1), y_sum >> (shift + 1), rect.right, rect.bottom);

		if (intersect(draw_rect, clip_rect))
		{
			t_screen_rect visible_rect = intersection(draw_rect, clip_rect);
			int           visible_source_x = ((source_x + (dest_rect.width() >> 1)) >> shift) + (visible_rect.left - draw_rect.left);

			bit_blt_horizontal_source(dest, visible_rect.top_left(), source, visible_source_x, visible_rect.size());
		}
		draw_rect.left = x_sum;
		draw_rect.top = dest_rect.top << 1;
		draw_rect.right = dest_rect.right << 1;
		draw_rect.bottom = y_sum;
		bit_blt_horizontal_source_bottom_right_helper(dest, draw_rect, source, (source_x << 1) + dest_rect.width(), clip_rect, shift + 1);
		draw_rect.left = dest_rect.left << 1;
		draw_rect.top = y_sum;
		draw_rect.right = x_sum;
		draw_rect.bottom = dest_rect.bottom << 1;
		bit_blt_horizontal_source_bottom_right_helper(dest, draw_rect, source, source_x << 1, clip_rect, shift + 1);
	}

	template <class t_pixel>
	void bit_blt_horizontal_source_bottom_right(t_abstract_bitmap<t_pixel>& dest, t_screen_rect const& dest_rect,
	                                            t_bitmap_1d<t_pixel> const& source, int source_x, t_screen_rect const& clip_rect)
	{
		bit_blt_horizontal_source_bottom_right_helper(dest, dest_rect, source, source_x, clip_rect, 0);
	}

	// Lets the drawing functions draw into a line.
	template <class t_pixel>
	class t_bitmap_1d_to_2d_horizontal_adapter : public t_abstract_bitmap<t_pixel>
	{
	public:
		t_bitmap_1d_to_2d_horizontal_adapter(t_bitmap_1d<t_pixel>& bitmap);
	};

	template <class t_pixel>
	inline t_bitmap_1d_to_2d_horizontal_adapter<t_pixel>::t_bitmap_1d_to_2d_horizontal_adapter(t_bitmap_1d<t_pixel>& bitmap)
		: t_abstract_bitmap<t_pixel>(bitmap.get_size(), 1, bitmap.get_size() * sizeof(t_pixel), bitmap.get_data_ptr())
	{
	}

	// What the darkness of a tile at the border looks like at its middle, from one side to the
	// other. The margin goes on with it.
	VA(0x0077d780, 0xb9)
	void draw_tile_half_horizontal_shroud_mask(t_abstract_adventure_map const& adventure_map, int team,
	                                           t_level_map_point_2d const& point, bool left, t_bitmap_1d<unsigned char>& dest)
	{
		t_bitmap_1d_to_2d_horizontal_adapter<unsigned char> dest_2d(dest);

		draw_tile_shroud_mask(adventure_map, team, point, t_quad<int>(0, 0, 0, 0), dest_2d,
		                      t_screen_point(left ? 0 : -k_margin_column_width, 1 - k_adventure_tile_height / 2),
		                      t_screen_rect(0, 0, k_margin_column_width, 1));
	}

	inline t_bitmap_1d<unsigned char>& get_margin_column_shroud_mask()
	{
		static t_bitmap_1d<unsigned char> instance(k_margin_column_width);

		return instance;
	}
}

class t_map_renderer::t_impl : private t_idle_processor
{
public:
	// Shows the map to the functions that draw the ground.
	class t_draw_terrain_map_adapter
	{
	public:
		t_draw_terrain_map_adapter(t_impl& map_renderer)
			: m_map_renderer(map_renderer)
		{
		}

		t_metatile_map const& get_metatile_map() const
		{
			return m_map_renderer.get_internal_map_data().get_metatile_map();
		}
		t_screen_point get_screen_point(t_map_point_2d const& point) const
		{
			return m_map_renderer.m_map.get_screen_point(point);
		}
		int get_size() const
		{
			return m_map_renderer.m_map.get_size();
		}
		t_abstract_tile const& get_tile(t_level_map_point_2d const& point) const
		{
			return m_map_renderer.m_map.get_tile(point);
		}
		t_quad<t_abstract_tile_vertex const&> get_tile_vertex_quad(t_level_map_point_2d const& point) const
		{
			return m_map_renderer.m_map.get_tile_vertex_quad(point);
		}
		t_screen_point get_view_size() const
		{
			return m_map_renderer.m_map.get_view_size();
		}
		bool is_valid(t_map_point_2d const& point) const
		{
			return m_map_renderer.m_map.is_valid(point);
		}

	private:
		t_impl& m_map_renderer;
	};

	class t_draw_tile_shroud_mask_func
	{
	public:
		t_draw_tile_shroud_mask_func(t_abstract_bitmap<unsigned char>& dest, t_abstract_adventure_map const& adventure_map, int team)
			: m_dest(dest), m_map(adventure_map), m_team_view(team)
		{
			assert(m_team_view >= 0);
		}

		void operator()(t_draw_terrain_map_adapter, t_level_map_point_2d const& point, t_screen_point const& pos,
		                t_screen_rect const& clip_rect) const;

	private:
		t_abstract_bitmap<unsigned char>& m_dest;
		t_abstract_adventure_map const&   m_map;
		int                               m_team_view;
	};

	class t_draw_tile_passability_func
	{
	public:
		t_draw_tile_passability_func(t_abstract_adventure_map const& adventure_map, t_abstract_bitmap<unsigned short>& dest)
			: m_map(adventure_map), m_dest(dest)
		{
		}

		void operator()(t_draw_terrain_map_adapter, t_level_map_point_2d const& point, t_screen_point const& pos,
		                t_screen_rect const& clip_rect) const
		{
			draw_tile_passability(m_map, point, m_dest, pos, clip_rect);
		}

	private:
		t_abstract_adventure_map const&    m_map;
		t_abstract_bitmap<unsigned short>& m_dest;
	};

	class t_draw_tile_color_func
	{
	public:
		t_draw_tile_color_func(t_abstract_adventure_map const& adventure_map, t_obstacle_brush_layer_map const& layer_map,
		                       t_abstract_bitmap<unsigned short>& dest)
			: m_map(adventure_map), m_dest(dest), m_obstacle_brush_layer_map(layer_map)
		{
			build_obstacle_brush_layer_colors(m_obstacle_brush_layer_map.get_max_layer() + 1, m_colors);
		}

		void operator()(t_draw_terrain_map_adapter, t_level_map_point_2d const& point, t_screen_point const& pos,
		                t_screen_rect const& clip_rect) const
		{
			draw_tile_color(m_map, m_obstacle_brush_layer_map, m_colors, point, m_dest, pos, clip_rect);
		}

	private:
		t_abstract_adventure_map const&    m_map;
		t_abstract_bitmap<unsigned short>& m_dest;
		t_obstacle_brush_layer_map const&  m_obstacle_brush_layer_map;
		std::vector<unsigned short>        m_colors;
	};

	t_impl(t_map_renderer& map_renderer, t_map_renderer_client* client, t_abstract_adventure_map const& adventure_map);
	virtual ~t_impl();

	bool        add_animating_object_id(int object_id);
	void        adjust_object_animation_for_shroud_change(t_vector_set<t_map_point_2d> const& points, t_clip_list& clip_list);
	void        adjust_object_visibility_for_visibility_change(t_vector_set<t_visibility_point> const& points,
	                                                           t_clip_list&                            clip_list);
	t_clip_list build_clip_list(t_vector_set<t_map_point_2d> const& points) const;
	t_clip_list build_clip_list_for_shroud(t_vector_set<t_map_point_2d> const& points) const;
	t_vector_set<t_map_point_2d> build_map_rect_point_set(t_map_point_2d const& point, t_map_point_2d const& size) const;
	void                         clear_animating_object_ids();
	void                         dirty(t_screen_rect const& rect);
	void                         dirty(t_clip_list const& clip_list);
	void                         draw_bottom_edge(t_screen_rect const& original_rect, t_screen_rect const& view_rect);
	void                         draw_bottom_left_edge(t_screen_rect const& original_rect, t_screen_rect const& view_rect);
	void                         draw_bottom_margin_column(t_screen_rect const& rect, int column);
	void           draw_bottom_margin_column_shroud_mask(int column, t_screen_rect const& rect, t_screen_point const& offset);
	void           draw_bottom_right_edge(t_screen_rect const& original_rect, t_screen_rect const& view_rect);
	void           draw_edges_and_adjust_rect(t_screen_rect& rect);
	void           draw_left_edge(t_screen_rect const& original_rect, t_screen_rect const& view_rect);
	void           draw_map(t_screen_rect const& original_rect);
	void           draw_map_margins(t_screen_rect const& rect);
	void           draw_objects(t_screen_rect const& rect);
	void           draw_passability(t_screen_rect const& rect);
	void           draw_right_edge(t_screen_rect const& original_rect, t_screen_rect const& view_rect);
	void           draw_shroud(t_screen_rect const& rect);
	void           draw_terrain(t_screen_rect const& rect);
	void           draw_tile_colors(t_screen_rect const& rect);
	void           draw_to_shroud_mask(t_screen_rect const& rect, t_screen_point const& dest_point);
	void           draw_top_edge(t_screen_rect const& original_rect, t_screen_rect const& view_rect);
	void           draw_top_left_edge(t_screen_rect const& original_rect, t_screen_rect const& view_rect);
	void           draw_top_margin_column(t_screen_rect const& rect, int column);
	void           draw_top_margin_column_shroud_mask(int column, t_screen_rect const& rect, t_screen_point const& offset);
	void           draw_top_right_edge(t_screen_rect const& original_rect, t_screen_rect const& view_rect);
	void           enable_animation(bool enable);
	t_screen_point get_adv_object_screen_point(int object_id) const;
	unsigned long  get_last_update_time(int object_id) const;
	unsigned long  get_last_update_time(int object_id, t_abstract_adv_object const& object) const;
	void           invalidate(std::map<int, int> const& height_changes, t_clip_list& clip_list);
	void           invalidate_object(t_abstract_adv_object const& object, t_level_map_point_3d const& point, unsigned long time,
	                                 t_clip_list& clip_list);
	void           invalidate_object(int object_id, unsigned long time, t_clip_list& clip_list);
	void           invalidate_object_if_visible(int object_id, unsigned long time, t_clip_list& clip_list);
	void           on_adv_object_moved(int object_id);
	void           on_adv_object_moved(int object_id, int level, t_vector_set<t_map_point_2d> const& points,
	                                   std::map<int, int> const& height_changes, std::map<int, int> const& top_margin_changes,
	                                   std::map<int, int> const& bottom_margin_changes);
	void           on_adv_object_placed(int object_id);
	void           on_adv_object_placed(int object_id, int level, t_vector_set<t_map_point_2d> const& points,
	                                    std::map<int, int> const& height_changes, std::map<int, int> const& top_margin_changes,
	                                    std::map<int, int> const& bottom_margin_changes);
	void           on_adv_object_removed(t_abstract_adv_object const& object, t_level_map_point_2d const& point);
	virtual void   on_idle();
	void           on_moving_adv_object(int object_id);
	void           on_multiple_adv_objects_placed(t_vector_set<int> const& object_ids, int level,
	                                              t_vector_set<t_map_point_2d> const& points,
	                                              std::map<int, int> const&           top_margin_changes,
	                                              std::map<int, int> const&           bottom_margin_changes,
	                                              std::map<int, int> const&           height_changes);
	void           on_multiple_adv_objects_removed();
	void           on_removing_adv_object(int object_id);
	void           on_removing_multiple_adv_objects(t_vector_set<int> const& object_ids);
	void           on_rock_terrain_changed(int level, t_vector_set<t_map_point_2d> const& points,
	                                       t_vector_set<int> const& object_ids);
	void           on_terrain_changed(int level, t_vector_set<t_map_point_2d> const& points,
	                                  std::map<int, int> const& top_margin_changes,
	                                  std::map<int, int> const& bottom_margin_changes);
	void           on_terrain_changed(int level, t_vector_set<t_map_point_2d> const& points,
	                                  std::map<int, int> const& height_changes, std::map<int, int> const& top_margin_changes,
	                                  std::map<int, int> const& bottom_margin_changes);
	void           on_terrain_changed_helper(t_vector_set<t_map_point_2d> const& points,
	                                         std::map<int, int> const& top_margin_changes,
	                                         std::map<int, int> const& bottom_margin_changes, t_clip_list& clip_list);
	void           on_visibility_changed(int team, int level, t_vector_set<t_visibility_point> const& visibility_points,
	                                     t_vector_set<t_map_point_2d> const& shroud_points);
	void           record_animating_object_ids_in_rect(t_screen_rect const& rect);
	bool           record_if_animating(int object_id);
	void           reevaluate_animating_object_ids();
	void           reevaluate_animating_object_ids(std::map<int, int> const& height_changes);
	void           refresh_terrain(t_clip_list const& clip_list);
	void           refresh_terrain(t_vector_set<t_map_point_2d> const& points, t_clip_list& clip_list);
	void           remove_animating_object_id(int object_id);
	t_vector_set<int>::const_iterator remove_animating_object_id(t_vector_set<int>::const_iterator object_id);
	void                              update_shroud_mask(t_screen_rect const& rect);
	void                              update_terrain_buffer(t_screen_rect const& rect);

	t_internal_map_data& get_internal_map_data() const
	{
		return *m_internal_map->second;
	}
	bool is_under_fog_of_war(int object_id) const
	{
		return ::is_under_fog_of_war(m_map, m_team_view, object_id);
	}

	t_map_renderer&                                    m_map_renderer;
	t_map_renderer_client*                             m_client;
	t_abstract_adventure_map const&                    m_map;
	t_internal_map_data_map::iterator                  m_internal_map;
	t_counted_ptr<t_internal_map_data_map>             m_internal_map_list; // which must live as long as we do
	unsigned long                                      m_last_update_time;
	t_vector_set<int>                                  m_animating_object_ids;
	bool                                               m_is_animation_enabled; // the owner sets it first, not the constructor
	bool                                               m_view_grid;
	int                                                m_view_level;
	t_screen_point                                     m_view_pos;
	t_screen_point                                     m_view_size;
	t_shared_ptr<t_abstract_bitmap<unsigned short> >   m_back_buffer;
	// The ground and the darkness stay where they are in the two buffers below when the view moves,
	// and what comes in is drawn over what goes out. So the upper left corner of the view stands at
	// m_origin, and the view lies there in up to four parts. 1 is its upper left one:
	//
	//      +-------+----+
	//      |   4   | 3  |
	//      +-------+----+ <- m_origin
	//      |   2   | 1  |
	//      +-------+----+
	//
	t_screen_point                                     m_origin;
	t_owned_ptr<t_memory_bitmap<unsigned short> >      m_terrain_buffer;
	t_owned_ptr<t_memory_bitmap<unsigned char> >       m_shroud_mask;
	t_clip_list                                        m_unknown_78; // Dead in retail (never used)
	t_sorted_clip_list                                 m_sorted_dirty_list;
	int                                                m_team_view; // less than 0 shows everything
	bool                                               m_view_passability;
	t_clip_list                                        m_unknown_114; // Dead in retail (never read)
	t_clip_list                                        m_unknown_134; // Dead in retail (never used)
	t_border_frame_layers                              m_border_frame;
	t_margin_texture_layers                            m_margin_texture;
	t_counted_ptr<t_obstacle_brush_layer_map>          m_obstacle_brush_layer_map;
}; // SIZE(t_impl, 0x17c)

void t_map_renderer_client::on_rects_dirtied(std::vector<t_screen_rect> const& rects)
{
}

void t_map_renderer_client::on_view_moved(int level, t_screen_point const& pos, t_screen_point const& size)
{
}

void t_map_renderer::t_impl::t_draw_tile_shroud_mask_func::operator()(t_draw_terrain_map_adapter,
                                                                      t_level_map_point_2d const& point,
                                                                      t_screen_point const&       pos,
                                                                      t_screen_rect const&        clip_rect) const
{
	draw_tile_shroud_mask(m_map, m_team_view, point, m_dest, pos, clip_rect);
}

VA(0x0077d840, 0x38b)
t_map_renderer::t_impl::t_impl(t_map_renderer& map_renderer, t_map_renderer_client* client,
                               t_abstract_adventure_map const& adventure_map)
	: t_idle_processor(1, k_minimum_idle_delay), m_map_renderer(map_renderer), m_client(client), m_map(adventure_map),
	  m_last_update_time(get_time()), m_view_grid(false), m_view_level(k_map_level_surface),
	  m_view_pos(0, -k_max_tile_height), m_view_size(0, 0), m_origin(0, 0), m_team_view(k_team_view_everything),
	  m_view_passability(false)
{
	m_internal_map_list = get_internal_map_list();

	t_internal_map_data_map::iterator internal_map = m_internal_map_list->find(&adventure_map);

	if (internal_map != m_internal_map_list->end())
	{
		m_internal_map = internal_map;
		m_internal_map->second->add_map_renderer(&m_map_renderer, m_obstacle_brush_layer_map);
	}
	else
	{
		t_counted_ptr<t_internal_map_data> new_data(new t_internal_map_data(adventure_map));

		m_internal_map = m_internal_map_list->insert(std::make_pair(&adventure_map, new_data)).first;
		// Evidence: the debug build has this assert and the one in the destructor, by the number of
		// their calls and the distances.
		assert(m_internal_map_list->find(&adventure_map) == m_internal_map);
		try
		{
			m_internal_map->second->add_map_renderer(&m_map_renderer, m_obstacle_brush_layer_map);
		}
		catch (...)
		{
			m_internal_map_list->erase(m_internal_map);
			throw;
		}
	}
}

VA(0x0077dcf0, 0x1ee)
t_map_renderer::t_impl::~t_impl()
{
	int renderer_count = m_internal_map->second->remove_map_renderer(&m_map_renderer);

	if (renderer_count <= 0)
	{
		assert(m_internal_map_list->find(m_internal_map->first) == m_internal_map);
		m_internal_map_list->erase(m_internal_map);
	}
}

bool t_map_renderer::t_impl::add_animating_object_id(int object_id)
{
	bool was_empty = m_animating_object_ids.empty();
	bool is_new = m_animating_object_ids.insert(object_id).second;

	if (was_empty && m_is_animation_enabled && !is_active())
		resume_idle_processing();
	return is_new;
}

VA(0x0077dee0, 0x3e8)
void t_map_renderer::t_impl::adjust_object_animation_for_shroud_change(t_vector_set<t_map_point_2d> const& points,
                                                                       t_clip_list&                        clip_list)
{
	t_vector_set<int>                            visible_object_ids;
	t_vector_set<int>                            hidden_object_ids;
	t_vector_set<t_map_point_2d>::const_iterator point;
	t_vector_set<t_map_point_2d>::const_iterator end_point = points.end();

	for (point = points.begin(); point != end_point; ++point)
	{
		t_abstract_adventure_tile const& tile = m_map.get_tile(t_level_map_point_2d(*point, m_view_level));
		t_vector_set<int>&               object_ids =
			tile.get_visibility(m_team_view) == k_tile_visible ? visible_object_ids : hidden_object_ids;
		int                              object_count = tile.get_intersecting_object_count();

		for (int i = 0; i < object_count; i++)
		{
			int                          object_id = tile.get_intersecting_object_id(i);
			t_abstract_adv_object const& object = m_map.get_object(object_id);

			if (object.animates())
				object_ids.insert(object_id);
		}
	}

	t_vector_set<int>::const_iterator iterator;
	t_vector_set<int>::const_iterator stop;

	stop = hidden_object_ids.end();
	for (iterator = hidden_object_ids.begin(); iterator != stop; ++iterator)
	{
		int object_id = *iterator;

		// Both the picture it has now and the first one, with which it stands still.
		if (is_under_fog_of_war(object_id) && m_animating_object_ids.find(object_id) != m_animating_object_ids.end())
		{
			invalidate_object(object_id, m_last_update_time, clip_list);
			invalidate_object(object_id, 0, clip_list);
			remove_animating_object_id(object_id);
		}
	}
	stop = visible_object_ids.end();
	for (iterator = visible_object_ids.begin(); iterator != stop; ++iterator)
	{
		int object_id = *iterator;

		if (record_if_animating(object_id))
		{
			invalidate_object(object_id, m_last_update_time, clip_list);
			invalidate_object(object_id, 0, clip_list);
		}
	}
}

VA(0x0077e2f0, 0x40b)
void t_map_renderer::t_impl::adjust_object_visibility_for_visibility_change(t_vector_set<t_visibility_point> const& points,
                                                                            t_clip_list&                            clip_list)
{
	t_vector_set<int>                                revealed_object_ids;
	t_vector_set<int>                                hidden_object_ids;
	t_vector_set<t_visibility_point>::const_iterator point;
	t_vector_set<t_visibility_point>::const_iterator end_point = points.end();

	for (point = points.begin(); point != end_point; ++point)
	{
		t_abstract_adventure_tile const& tile = m_map.get_tile(t_level_map_point_2d(*point, m_view_level));
		t_tile_visibility                visibility = tile.get_visibility(m_team_view);
		// More is seen here than before: the tile itself, or what is hidden on it.
		bool                             is_revealed
			= visibility > point->get_visibility()
			  || (visibility == point->get_visibility() && tile.get_anti_stealth(m_team_view) > point->get_anti_stealth());
		t_vector_set<int>&               object_ids = is_revealed ? revealed_object_ids : hidden_object_ids;
		int                              object_count = tile.get_intersecting_object_count();

		for (int i = 0; i < object_count; i++)
		{
			int                          object_id = tile.get_intersecting_object_id(i);
			t_abstract_adv_object const& object = m_map.get_object(object_id);

			if (object.can_be_hidden())
				object_ids.insert(object_id);
		}
	}

	t_vector_set<int>::const_iterator iterator;
	t_vector_set<int>::const_iterator stop;

	stop = hidden_object_ids.end();
	for (iterator = hidden_object_ids.begin(); iterator != stop; ++iterator)
	{
		int object_id = *iterator;

		t_abstract_adv_object const& object = m_map.get_object(object_id);

		if (!object.is_visible_to(m_team_view))
		{
			invalidate_object(object_id, get_last_update_time(object_id, object), clip_list);
			if (object.animates())
				remove_animating_object_id(object_id);
		}
	}
	stop = revealed_object_ids.end();
	for (iterator = revealed_object_ids.begin(); iterator != stop; ++iterator)
	{
		int object_id = *iterator;

		t_abstract_adv_object const& object = m_map.get_object(object_id);

		if (object.is_visible_to(m_team_view))
		{
			record_if_animating(object_id);
			invalidate_object(object_id, get_last_update_time(object_id, object), clip_list);
		}
	}
}

VA(0x0077e700, 0x1c5)
t_clip_list t_map_renderer::t_impl::build_clip_list(t_vector_set<t_map_point_2d> const& points) const
{
	t_screen_rect                                view_rect(0, 0, m_view_size.x, m_view_size.y);
	t_clip_list                                  result;
	t_vector_set<t_map_point_2d>::const_iterator point;
	t_vector_set<t_map_point_2d>::const_iterator end_point = points.end();

	for (point = points.begin(); point != end_point; ++point)
	{
		t_map_point_2d tile_point = *point;
		t_screen_point screen_point = m_map.get_screen_point(tile_point);

		screen_point -= m_view_pos;
		screen_point.x -= k_adventure_tile_width / 2;

		t_quad<t_abstract_adventure_tile_vertex const&> vertices =
			m_map.get_tile_vertex_quad(t_level_map_point_2d(tile_point, m_view_level));
		int left_y = screen_point.y + k_adventure_tile_height / 2 - vertices.left.get_height();
		int top = screen_point.y - vertices.top.get_height();
		int right_y = screen_point.y + k_adventure_tile_height / 2 - vertices.right.get_height();
		int bottom = screen_point.y + k_adventure_tile_height - vertices.bottom.get_height();

		if (left_y < top)
			top = left_y;
		else if (left_y > bottom)
			bottom = left_y;
		if (right_y < top)
			top = right_y;
		else if (right_y > bottom)
			bottom = right_y;

		t_screen_rect rect(screen_point.x, top, screen_point.x + k_adventure_tile_width, bottom);

		if (intersect(rect, view_rect))
			result += intersection(rect, view_rect);
	}
	return result;
}

// The darkness of the outermost tiles goes on in the margins.
VA(0x0077e8d0, 0x22d)
t_clip_list t_map_renderer::t_impl::build_clip_list_for_shroud(t_vector_set<t_map_point_2d> const& points) const
{
	t_screen_rect                                view_rect(0, 0, m_view_size.x, m_view_size.y);
	t_clip_list                                  result;
	t_vector_set<t_map_point_2d>::const_iterator point;
	t_vector_set<t_map_point_2d>::const_iterator end_point = points.end();

	for (point = points.begin(); point != end_point; ++point)
	{
		t_map_point_2d tile_point = *point;
		t_screen_point screen_point = m_map.get_screen_point(tile_point);

		screen_point -= m_view_pos;
		screen_point.x -= k_adventure_tile_width / 2;

		t_quad<t_abstract_adventure_tile_vertex const&> vertices =
			m_map.get_tile_vertex_quad(t_level_map_point_2d(tile_point, m_view_level));
		int left_y = screen_point.y + k_adventure_tile_height / 2 - vertices.left.get_height();
		int top = screen_point.y - vertices.top.get_height();
		int right_y = screen_point.y + k_adventure_tile_height / 2 - vertices.right.get_height();
		int bottom = screen_point.y + k_adventure_tile_height - vertices.bottom.get_height();

		if (left_y < top)
			top = left_y;
		else if (left_y > bottom)
			bottom = left_y;
		if (right_y < top)
			top = right_y;
		else if (right_y > bottom)
			bottom = right_y;

		t_map_margin_type margin_type = compute_tile_point_margin_type(m_map, tile_point);

		if (margin_type == k_map_margin_top)
			top = -k_max_tile_height - m_view_pos.y;
		else if (margin_type == k_map_margin_bottom)
			bottom = m_map.get_view_size().y - m_view_pos.y;

		t_screen_rect rect(screen_point.x, top, screen_point.x + k_adventure_tile_width, bottom);

		if (intersect(rect, view_rect))
			result += intersection(rect, view_rect);
	}
	return result;
}

VA(0x0077eb00, 0x1b5)
t_vector_set<t_map_point_2d> t_map_renderer::t_impl::build_map_rect_point_set(t_map_point_2d const& point,
                                                                              t_map_point_2d const& size) const
{
	int map_size = m_map.get_size();
	int start_row = point.row;

	if (start_row < 0)
		start_row = 0;

	int stop_row = point.row + size.row;

	if (stop_row > map_size)
		stop_row = map_size;

	t_vector_set<t_map_point_2d> result;
	t_map_point_2d               cell;

	for (cell.row = start_row; cell.row < stop_row; cell.row++)
	{
		int row_start = m_map.get_row_start(cell.row);
		int start_column = point.column;

		if (start_column < row_start)
			start_column = row_start;

		int row_end = m_map.get_row_end(cell.row);
		int stop_column = point.column + size.column;

		if (stop_column > row_end)
			stop_column = row_end;
		for (cell.column = start_column; cell.column < stop_column; cell.column++)
			result.insert(cell);
	}
	return result;
}

inline void t_map_renderer::t_impl::enable_animation(bool enable)
{
	if (enable == m_is_animation_enabled)
		return;
	m_is_animation_enabled = enable;
	if (enable)
	{
		if (!is_active() && !m_animating_object_ids.empty())
			resume_idle_processing();
	}
	else if (is_active())
		suspend_idle_processing();
}

VA(0x0077ecc0, 0x4a)
void t_map_renderer::t_impl::clear_animating_object_ids()
{
	if (!m_animating_object_ids.empty())
	{
		m_animating_object_ids.clear();
		if (is_active())
			suspend_idle_processing();
	}
}

VA(0x0077ed10, 0xb8)
void t_map_renderer::t_impl::dirty(t_screen_rect const& rect)
{
	m_sorted_dirty_list.insert(rect, false);

	static std::vector<t_screen_rect> rects(1);

	rects.front() = rect;
	m_map_renderer.on_rects_dirtied(rects);
}

VA(0x0077edf0, 0x159)
void t_map_renderer::t_impl::dirty(t_clip_list const& clip_list)
{
	std::list<t_screen_rect>::const_iterator rect = clip_list.begin();

	while (rect != clip_list.end())
	{
		m_sorted_dirty_list.insert(*rect, false);
		rect++;
	}

	static std::vector<t_screen_rect> rects;

	std::copy(clip_list.begin(), clip_list.end(), std::back_inserter(rects));
	try
	{
		m_map_renderer.on_rects_dirtied(rects);
	}
	catch (...)
	{
		rects.clear();
		throw;
	}
	rects.clear();
}

// The four sides and the four corners of the frame. Beyond the frame all is black.
VA(0x0077ef70, 0x1a8)
void t_map_renderer::t_impl::draw_bottom_edge(t_screen_rect const& original_rect, t_screen_rect const& view_rect)
{
	assert(original_rect.bottom > view_rect.bottom);
	assert(original_rect.width() > 0);

	t_screen_rect rect = original_rect;

	if (rect.top < view_rect.bottom)
		rect.top = view_rect.bottom;
	if (rect.left < view_rect.left)
	{
		draw_bottom_left_edge(rect, view_rect);
		rect.left = view_rect.left;
		if (rect.width() <= 0)
			return;
	}
	if (rect.right > view_rect.right)
	{
		draw_bottom_right_edge(rect, view_rect);
		rect.right = view_rect.right;
		if (rect.width() <= 0)
			return;
	}

	t_bitmap_layer const& layer = m_border_frame.get_bottom();
	int                   height = layer.get_height();

	if (rect.bottom > view_rect.bottom + height)
	{
		t_screen_rect fill_rect = rect;

		if (fill_rect.top < view_rect.bottom + height)
			fill_rect.top = view_rect.bottom + height;
		fill(*m_back_buffer, fill_rect, k_black);
		rect.bottom = fill_rect.top;
		if (rect.height() < 0)
			return;
	}
	assert(rect.height() <= height);

	int           width = layer.get_width();
	int           left = (rect.left - view_rect.left) / width * width + view_rect.left;
	int           right = left + width;
	t_screen_rect draw_rect(rect.left, rect.top, right, rect.bottom);

	assert(draw_rect.left - left >= 0);

	int source_top = rect.top - view_rect.bottom;

	// Chosen for the match, not proven: `end`, and `is_last` that is set to false twice. In the
	// debug build this loop has the size of `for (;;)` and 10 bytes more in front of top_left(),
	// in all four edges. Complete, the Chinese edition, 2.2, 1.1, 1.0 and the campaign editor fit
	// this text, too. None of them fits a bool that takes the comparison, with or without
	// `== true` behind it, or __min.
	for (;;)
	{
		int  end = rect.right;
		bool is_last = false;

		if (draw_rect.right >= end)
		{
			draw_rect.right = end;
			is_last = true;
		}
		else
			is_last = false;
		layer.draw_to(t_screen_rect(t_screen_point(draw_rect.left - left, source_top), draw_rect.size()), *m_back_buffer,
		              draw_rect.top_left());
		if (is_last)
			break;
		left = draw_rect.right;
		draw_rect.left = draw_rect.right;
		draw_rect.right += width;
	}
}

VA(0x0077f120, 0x149)
void t_map_renderer::t_impl::draw_bottom_left_edge(t_screen_rect const& original_rect, t_screen_rect const& view_rect)
{
	assert(original_rect.left < view_rect.left);
	assert(original_rect.bottom > view_rect.bottom);

	t_screen_rect rect = original_rect;

	if (rect.right > view_rect.left)
		rect.right = view_rect.left;

	t_bitmap_layer const& layer = m_border_frame.get_bottom_left();
	int                   height = layer.get_height();

	if (rect.bottom > view_rect.bottom + height)
	{
		t_screen_rect fill_rect = rect;

		if (fill_rect.top < view_rect.bottom + height)
			fill_rect.top = view_rect.bottom + height;
		fill(*m_back_buffer, fill_rect, k_black);
		rect.bottom = fill_rect.top;
		if (rect.height() <= 0)
			return;
	}

	int width = layer.get_width();

	if (rect.left < view_rect.left - width)
	{
		t_screen_rect fill_rect = rect;

		if (fill_rect.right > view_rect.left - width)
			fill_rect.right = view_rect.left - width;
		fill(*m_back_buffer, fill_rect, k_black);
		rect.left = fill_rect.right;
		if (rect.width() <= 0)
			return;
	}
	assert(rect.height() <= height);
	assert(rect.width() <= width);

	t_screen_rect source_rect = rect;

	source_rect -= view_rect.bottom_left() - t_screen_point(width, 0);
	layer.draw_to(source_rect, *m_back_buffer, rect.top_left());
}

VA(0x0077f270, 0x1fb)
void t_map_renderer::t_impl::draw_bottom_margin_column(t_screen_rect const& rect, int column)
{
	t_internal_map_data const& internal_map_data = get_internal_map_data();
	int                        left_height = internal_map_data.get_bottom_margin_point_height(m_view_level, column);
	int                        right_height = internal_map_data.get_bottom_margin_point_height(m_view_level, column + 1);
	int                        view_size_y = m_map.get_view_size().y;
	t_screen_rect              column_rect;

	column_rect.left = column * k_margin_column_width;
	column_rect.right = column_rect.left + k_margin_column_width;
	column_rect.bottom = view_size_y;
	column_rect.top = view_size_y - (left_height < right_height ? left_height : right_height);
	column_rect -= m_view_pos;

	t_bitmap_layer const& layer = m_margin_texture.get_bottom();

	if (intersect(column_rect, rect))
	{
		t_screen_rect  visible_rect = intersection(column_rect, rect);
		t_screen_point offset = visible_rect.top_left() + m_view_pos;

		wrap_draw(*m_back_buffer, visible_rect.top_left(), layer, offset, visible_rect.size());
	}
	if (left_height == right_height)
		return;
	column_rect.bottom = column_rect.top;
	if (left_height < right_height)
		column_rect.top += left_height - right_height;
	else
		column_rect.top += right_height - left_height;

	t_screen_point offset = column_rect.top_left() + m_view_pos;

	if (left_height < right_height)
		wrap_draw_bottom_right(*m_back_buffer, column_rect, layer, offset, rect);
	else
		wrap_draw_bottom_left(*m_back_buffer, column_rect, layer, offset, rect);
}

VA(0x0077f470, 0x33a)
void t_map_renderer::t_impl::draw_bottom_margin_column_shroud_mask(int column, t_screen_rect const& rect, t_screen_point const& offset)
{
	assert(m_team_view >= 0);

	t_internal_map_data const& internal_map_data = get_internal_map_data();
	int                        left_height = internal_map_data.get_bottom_margin_point_height(m_view_level, column);
	int                        right_height = internal_map_data.get_bottom_margin_point_height(m_view_level, column + 1);
	int                        view_size_y = m_map.get_view_size().y;
	t_screen_rect              column_rect;

	column_rect.left = column * k_margin_column_width;
	column_rect.right = column_rect.left + k_margin_column_width;
	column_rect.bottom = view_size_y;
	column_rect.top = view_size_y - (left_height < right_height ? right_height : left_height);
	column_rect -= offset;
	if (!intersect(column_rect, rect))
		return;

	t_level_map_point_2d        point(compute_bottom_margin_column_tile_point(m_map, column), m_view_level);
	bool                        left_half = (column & 1) == 0;
	t_bitmap_1d<unsigned char>& mask = get_margin_column_shroud_mask();

	draw_tile_half_horizontal_shroud_mask(m_map, m_team_view, point, left_half, mask);
	column_rect.top += left_height < right_height ? right_height - left_height : left_height - right_height;
	if (intersect(column_rect, rect))
	{
		t_screen_rect visible_rect = intersection(column_rect, rect);

		bit_blt_horizontal_source(*m_shroud_mask, visible_rect.top_left(), mask, visible_rect.left - column_rect.left,
		                          visible_rect.size());
	}
	column_rect.bottom = column_rect.top;
	if (left_height < right_height)
	{
		column_rect.top += left_height - right_height;
		bit_blt_horizontal_source_bottom_right(*m_shroud_mask, column_rect, mask, 0, rect);
	}
	else if (left_height > right_height)
	{
		column_rect.top += right_height - left_height;
		bit_blt_horizontal_source_bottom_left(*m_shroud_mask, column_rect, mask, 0, rect);
	}
}

VA(0x0077f7c0, 0x13e)
void t_map_renderer::t_impl::draw_bottom_right_edge(t_screen_rect const& original_rect, t_screen_rect const& view_rect)
{
	assert(original_rect.right > view_rect.right);
	assert(original_rect.bottom > view_rect.bottom);

	t_screen_rect rect = original_rect;

	if (rect.left < view_rect.right)
		rect.left = view_rect.right;

	t_bitmap_layer const& layer = m_border_frame.get_bottom_right();
	int                   height = layer.get_height();

	if (rect.bottom > view_rect.bottom + height)
	{
		t_screen_rect fill_rect = rect;

		if (fill_rect.top < view_rect.bottom + height)
			fill_rect.top = view_rect.bottom + height;
		fill(*m_back_buffer, fill_rect, k_black);
		rect.bottom = fill_rect.top;
		if (rect.height() <= 0)
			return;
	}

	int width = layer.get_width();

	if (rect.right > view_rect.right + width)
	{
		t_screen_rect fill_rect = rect;

		if (fill_rect.left < view_rect.right + width)
			fill_rect.left = view_rect.right + width;
		fill(*m_back_buffer, fill_rect, k_black);
		rect.right = fill_rect.left;
		if (rect.width() <= 0)
			return;
	}
	assert(rect.height() <= height);
	assert(rect.width() <= width);

	t_screen_rect source_rect = rect - view_rect.bottom_right();

	layer.draw_to(source_rect, *m_back_buffer, rect.top_left());
}

VA(0x0077f900, 0xe0)
void t_map_renderer::t_impl::draw_edges_and_adjust_rect(t_screen_rect& rect)
{
	t_screen_point map_view_size = m_map.get_view_size();
	t_screen_rect  view_rect(0, -k_max_tile_height, map_view_size.x, map_view_size.y);

	view_rect -= m_view_pos;
	if (rect.top < view_rect.top)
	{
		draw_top_edge(rect, view_rect);
		rect.top = view_rect.top;
		if (rect.height() <= 0)
			return;
	}
	if (rect.bottom > view_rect.bottom)
	{
		draw_bottom_edge(rect, view_rect);
		rect.bottom = view_rect.bottom;
		if (rect.height() <= 0)
			return;
	}
	if (rect.left < view_rect.left)
	{
		draw_left_edge(rect, view_rect);
		rect.left = view_rect.left;
		if (rect.width() <= 0)
			return;
	}
	if (rect.right > view_rect.right)
	{
		draw_right_edge(rect, view_rect);
		rect.right = view_rect.right;
	}
}

VA(0x0077f9e0, 0x13c)
void t_map_renderer::t_impl::draw_left_edge(t_screen_rect const& original_rect, t_screen_rect const& view_rect)
{
	assert(original_rect.top >= view_rect.top);
	assert(original_rect.bottom <= view_rect.bottom);

	t_screen_rect rect = original_rect;

	if (rect.right > view_rect.left)
		rect.right = view_rect.left;

	t_bitmap_layer const& layer = m_border_frame.get_left();
	int                   width = layer.get_width();

	if (rect.left < view_rect.left - width)
	{
		t_screen_rect fill_rect = rect;

		if (fill_rect.right > view_rect.left - width)
			fill_rect.right = view_rect.left - width;
		fill(*m_back_buffer, fill_rect, k_black);
		rect.left = fill_rect.right;
		if (rect.width() < 0)
			return;
	}
	assert(rect.width() <= width);

	int           height = layer.get_height();
	int           top = (rect.top - view_rect.top) / height * height + view_rect.top;
	int           bottom = top + height;
	t_screen_rect draw_rect(rect.left, rect.top, rect.right, bottom);

	assert(draw_rect.top - top >= 0);

	int source_left = rect.left - (view_rect.left - width);

	// Chosen for the match, not proven: `end` and the first `false`, see draw_bottom_edge.
	for (;;)
	{
		int  end = rect.bottom;
		bool is_last = false;

		if (draw_rect.bottom >= end)
		{
			draw_rect.bottom = end;
			is_last = true;
		}
		else
			is_last = false;
		layer.draw_to(t_screen_rect(t_screen_point(source_left, draw_rect.top - top), draw_rect.size()), *m_back_buffer,
		              draw_rect.top_left());
		if (is_last)
			break;
		top = draw_rect.bottom;
		draw_rect.top = draw_rect.bottom;
		draw_rect.bottom += height;
	}
}

VA(0x0077fb20, 0x138)
void t_map_renderer::t_impl::draw_map(t_screen_rect const& original_rect)
{
	assert(m_back_buffer.get() != NULL); // the debug build has an assertion of a member's pointer here; which one is ours
	assert(is_normalized(original_rect));
	if (original_rect.width() <= 0 || original_rect.height() <= 0)
		return;

	t_screen_rect rect = original_rect;

	draw_edges_and_adjust_rect(rect);
	if (rect.width() <= 0 || rect.height() <= 0)
		return;
	if (m_team_view != k_team_view_nothing)
	{
		draw_terrain(rect);
		draw_map_margins(rect);
		draw_objects(rect);
	}
	draw_shroud(rect);
	// Dead in retail (never reached): only the editor shows what can be passed
	// and an obstacle brush.
	if (m_view_passability)
		draw_passability(rect);
	if (m_obstacle_brush_layer_map != NULL)
		draw_tile_colors(rect);
}

VA(0x0077fc60, 0xaf)
void t_map_renderer::t_impl::draw_map_margins(t_screen_rect const& rect)
{
	if (rect.top + m_view_pos.y < 0)
	{
		int start_column = (rect.left + m_view_pos.x) / k_margin_column_width;
		int stop_column = (rect.right + m_view_pos.x + k_margin_column_width - 1) / k_margin_column_width;

		for (int column = start_column; column < stop_column; column++)
			draw_top_margin_column(rect, column);
	}
	if (rect.bottom + m_view_pos.y > m_map.get_view_size().y - k_max_tile_height)
	{
		int start_column = (rect.left + m_view_pos.x) / k_margin_column_width;
		int stop_column = (rect.right + m_view_pos.x + k_margin_column_width - 1) / k_margin_column_width;

		for (int column = start_column; column < stop_column; column++)
			draw_bottom_margin_column(rect, column);
	}
}

// What lies on the ground first, then the shadows, then the rest. At last an object that another
// one hides may show through it.
VA(0x0077fd10, 0x96b)
void t_map_renderer::t_impl::draw_objects(t_screen_rect const& rect)
{
	t_screen_rect  cells((rect.left + m_view_pos.x) >> k_view_cell_shift, (rect.top + m_view_pos.y) >> k_view_cell_shift,
	                     (rect.right + m_view_pos.x + (k_view_cell_size - 1)) >> k_view_cell_shift,
	                     (rect.bottom + m_view_pos.y + (k_view_cell_size - 1)) >> k_view_cell_shift);
	t_screen_point cell_point;

	for (cell_point.y = cells.top; cell_point.y < cells.bottom; cell_point.y++)
	{
		for (cell_point.x = cells.left; cell_point.x < cells.right; cell_point.x++)
		{
			t_screen_point cell_pos(cell_point.x << k_view_cell_shift, cell_point.y << k_view_cell_shift);

			cell_pos -= m_view_pos;

			t_screen_rect clip_rect(cell_pos, t_screen_point(k_view_cell_size, k_view_cell_size));

			clip_rect = intersection(clip_rect, rect);

			t_adventure_map_view_cell const&                         cell = m_map.get_view_cell(m_view_level, cell_point);
			t_adventure_map_view_cell::t_object_subimage_info const* subimage;

			for (subimage = cell.object_subimage_begin(); subimage != cell.object_subimage_end(); ++subimage)
			{
				int                          object_id = subimage->object_id;
				t_abstract_adv_object const& object = m_map.get_object(object_id);

				if (!object.subimage_is_underlay(subimage->subimage))
					break;
				if (!object.is_visible_to(m_team_view))
					continue;

				t_map_point_2d object_pos = m_map.get_object_pos(object_id);
				t_screen_point pos = m_map.get_screen_point(object_pos) - m_view_pos;

				pos.y -= m_map.get_object_height(object_id);

				t_screen_rect object_clip_rect = clip_rect - pos;
				unsigned long time = get_last_update_time(object_id, object);
				t_screen_rect object_rect = object.get_rect(time);

				if (intersect(object_clip_rect, object_rect))
					object.draw_subimage_to(subimage->subimage, time, intersection(object_clip_rect, object_rect), *m_back_buffer, pos,
					                        k_opaque_alpha);
			}
			for (int const* shadow = cell.shadow_begin(); shadow != cell.shadow_end(); ++shadow)
			{
				t_abstract_adv_object const& object = m_map.get_object(*shadow);

				if (!object.is_visible_to(m_team_view))
					continue;

				t_map_point_2d object_pos = m_map.get_object_pos(*shadow);
				t_screen_point pos = m_map.get_screen_point(object_pos) - m_view_pos;

				pos.y -= m_map.get_object_height(*shadow);

				t_screen_rect object_clip_rect = clip_rect - pos;
				unsigned long time = get_last_update_time(*shadow, object);
				t_screen_rect object_rect = object.get_shadow_rect(time);

				if (intersect(object_clip_rect, object_rect))
					object.draw_shadow_to(time, intersection(object_clip_rect, object_rect), *m_back_buffer, pos);
			}
			for (; subimage != cell.object_subimage_end(); ++subimage)
			{
				int                          object_id = subimage->object_id;
				t_abstract_adv_object const& object = m_map.get_object(object_id);

				if (!object.is_visible_to(m_team_view))
					continue;

				t_map_point_2d object_pos = m_map.get_object_pos(object_id);
				t_screen_point pos = m_map.get_screen_point(object_pos) - m_view_pos;

				pos.y -= m_map.get_object_height(object_id);

				t_screen_rect object_clip_rect = clip_rect - pos;
				unsigned long time = get_last_update_time(object_id, object);
				t_screen_rect object_rect = object.get_rect(time);

				if (intersect(object_clip_rect, object_rect))
					object.draw_subimage_to(subimage->subimage, time, intersection(object_clip_rect, object_rect), *m_back_buffer, pos,
					                        k_opaque_alpha);
			}

			bool is_covered = false;

			for (t_adventure_map_view_cell::t_const_reverse_iterator top_subimage = cell.object_subimage_rbegin();
			     top_subimage != cell.object_subimage_rend(); ++top_subimage)
			{
				int                          object_id = top_subimage->object_id;
				t_abstract_adv_object const& object = m_map.get_object(object_id);
				int                          subimage_num = top_subimage->subimage;

				if (object.subimage_is_underlay(subimage_num))
					break;
				if (!object.is_visible_to(m_team_view))
					continue;

				t_map_point_2d object_pos = m_map.get_object_pos(object_id);
				t_screen_point pos = m_map.get_screen_point(object_pos) - m_view_pos;

				pos.y -= m_map.get_object_height(object_id);

				t_screen_rect object_clip_rect = clip_rect - pos;
				unsigned long time = get_last_update_time(object_id, object);
				t_screen_rect object_rect = object.get_rect(time);

				if (intersect(object_clip_rect, object_rect))
				{
					if (object.visible_through_obstacles(subimage_num))
					{
						// With half of the opacity.
						if (is_covered)
							object.draw_subimage_to(subimage_num, time, intersection(object_clip_rect, object_rect), *m_back_buffer, pos, 8);
					}
					else
						is_covered = true;
				}
			}
		}
	}
}

VA(0x00780680, 0x129)
void t_map_renderer::t_impl::draw_right_edge(t_screen_rect const& original_rect, t_screen_rect const& view_rect)
{
	assert(original_rect.top >= view_rect.top);
	assert(original_rect.bottom <= view_rect.bottom);

	t_screen_rect rect = original_rect;

	if (rect.left < view_rect.right)
		rect.left = view_rect.right;

	t_bitmap_layer const& layer = m_border_frame.get_right();
	int                   width = layer.get_width();

	if (rect.right > view_rect.right + width)
	{
		t_screen_rect fill_rect = rect;

		if (fill_rect.left < view_rect.right + width)
			fill_rect.left = view_rect.right + width;
		fill(*m_back_buffer, fill_rect, k_black);
		rect.right = fill_rect.left;
		if (rect.width() < 0)
			return;
	}
	assert(rect.width() <= width);

	int           height = layer.get_height();
	int           top = (rect.top - view_rect.top) / height * height + view_rect.top;
	int           bottom = top + height;
	t_screen_rect draw_rect(rect.left, rect.top, rect.right, bottom);

	assert(draw_rect.top - top >= 0);

	int source_left = rect.left - view_rect.right;

	// Chosen for the match, not proven: `end` and the first `false`, see draw_bottom_edge.
	for (;;)
	{
		int  end = rect.bottom;
		bool is_last = false;

		if (draw_rect.bottom >= end)
		{
			draw_rect.bottom = end;
			is_last = true;
		}
		else
			is_last = false;
		layer.draw_to(t_screen_rect(t_screen_point(source_left, draw_rect.top - top), draw_rect.size()), *m_back_buffer,
		              draw_rect.top_left());
		if (is_last)
			break;
		top = draw_rect.bottom;
		draw_rect.top = draw_rect.bottom;
		draw_rect.bottom += height;
	}
}

// Lays the darkness over the picture, from each of the four parts of the mask at m_origin.
VA(0x007807b0, 0x490)
void t_map_renderer::t_impl::draw_shroud(t_screen_rect const& rect)
{
	if (m_team_view < 0)
		return;

	t_shroud_bitmap const& texture = get_shroud_texture();
	t_screen_rect          part;

	part.left = 0;
	part.top = 0;
	part.right = m_view_size.x - m_origin.x;
	part.bottom = m_view_size.y - m_origin.y;
	if (intersect(part, rect))
	{
		t_screen_rect visible_rect = intersection(part, rect);

		bit_blt_shroud_with_mask(*m_back_buffer, visible_rect.top_left(), texture, visible_rect.top_left() + m_view_pos, *m_shroud_mask,
		                         visible_rect.top_left() + m_origin, visible_rect.size());
	}
	part.left = part.right;
	part.right = m_view_size.x;
	if (intersect(part, rect))
	{
		t_screen_rect  visible_rect = intersection(part, rect);
		t_screen_point mask_point = visible_rect.top_left() + m_origin;

		mask_point.x -= m_view_size.x;
		bit_blt_shroud_with_mask(*m_back_buffer, visible_rect.top_left(), texture, visible_rect.top_left() + m_view_pos, *m_shroud_mask,
		                         mask_point, visible_rect.size());
	}
	part.left = 0;
	part.right = m_view_size.x - m_origin.x;
	part.top = part.bottom;
	part.bottom = m_view_size.y;
	if (intersect(part, rect))
	{
		t_screen_rect  visible_rect = intersection(part, rect);
		t_screen_point mask_point = visible_rect.top_left() + m_origin;

		mask_point.y -= m_view_size.y;
		bit_blt_shroud_with_mask(*m_back_buffer, visible_rect.top_left(), texture, visible_rect.top_left() + m_view_pos, *m_shroud_mask,
		                         mask_point, visible_rect.size());
	}
	part.left = part.right;
	part.right = m_view_size.x;
	if (intersect(part, rect))
	{
		t_screen_rect  visible_rect = intersection(part, rect);
		t_screen_point mask_point = visible_rect.top_left() + m_origin - m_view_size;

		bit_blt_shroud_with_mask(*m_back_buffer, visible_rect.top_left(), texture, visible_rect.top_left() + m_view_pos, *m_shroud_mask,
		                         mask_point, visible_rect.size());
	}
}

// Copies the ground from each of the four parts of its buffer at m_origin.
VA(0x00780c50, 0x455)
void t_map_renderer::t_impl::draw_terrain(t_screen_rect const& rect)
{
	t_screen_rect part;

	part.left = 0;
	part.top = 0;
	part.right = m_view_size.x - m_origin.x;
	part.bottom = m_view_size.y - m_origin.y;
	if (intersect(part, rect))
	{
		t_screen_rect visible_rect = intersection(part, rect);

		bit_blt(*m_back_buffer, visible_rect.top_left(), *m_terrain_buffer, visible_rect.top_left() + m_origin, visible_rect.size());
	}
	part.left = part.right;
	part.right = m_view_size.x;
	if (intersect(part, rect))
	{
		t_screen_rect  visible_rect = intersection(part, rect);
		t_screen_point source_point = visible_rect.top_left() + m_origin;

		source_point.x -= m_view_size.x;
		bit_blt(*m_back_buffer, visible_rect.top_left(), *m_terrain_buffer, source_point, visible_rect.size());
	}
	part.left = 0;
	part.right = m_view_size.x - m_origin.x;
	part.top = part.bottom;
	part.bottom = m_view_size.y;
	if (intersect(part, rect))
	{
		t_screen_rect  visible_rect = intersection(part, rect);
		t_screen_point source_point = visible_rect.top_left() + m_origin;

		source_point.y -= m_view_size.y;
		bit_blt(*m_back_buffer, visible_rect.top_left(), *m_terrain_buffer, source_point, visible_rect.size());
	}
	part.left = part.right;
	part.right = m_view_size.x;
	if (intersect(part, rect))
	{
		t_screen_rect  visible_rect = intersection(part, rect);
		t_screen_point source_point = visible_rect.top_left() + m_origin - m_view_size;

		bit_blt(*m_back_buffer, visible_rect.top_left(), *m_terrain_buffer, source_point, visible_rect.size());
	}
}

// What lies outside of the map has no darkness of its own; the frame covers it.
VA(0x007810b0, 0x313)
void t_map_renderer::t_impl::draw_to_shroud_mask(t_screen_rect const& rect, t_screen_point const& dest_point)
{
	assert(m_team_view >= 0);

	t_screen_point offset = m_view_pos + rect.top_left() - dest_point;
	t_screen_rect  dest_rect(dest_point, rect.size());
	t_screen_point map_view_size = m_map.get_view_size();
	t_screen_rect  map_rect(0, -k_max_tile_height, map_view_size.x, map_view_size.y);

	map_rect -= offset;
	if (!intersect(dest_rect, map_rect))
	{
		fill(*m_shroud_mask, dest_rect, 0);
		return;
	}
	if (dest_rect.left < map_rect.left)
	{
		t_screen_rect fill_rect(dest_rect.left, dest_rect.top, map_rect.left, dest_rect.bottom);

		fill(*m_shroud_mask, fill_rect, 0);
		dest_rect.left = map_rect.left;
	}
	if (dest_rect.right > map_rect.right)
	{
		t_screen_rect fill_rect(map_rect.right, dest_rect.top, dest_rect.right, dest_rect.bottom);

		fill(*m_shroud_mask, fill_rect, 0);
		dest_rect.right = map_rect.right;
	}
	if (dest_rect.top < map_rect.top)
	{
		t_screen_rect fill_rect(dest_rect.left, dest_rect.top, dest_rect.right, map_rect.top);

		fill(*m_shroud_mask, fill_rect, 0);
		dest_rect.top = map_rect.top;
	}
	if (dest_rect.bottom > map_rect.bottom)
	{
		t_screen_rect fill_rect(dest_rect.left, map_rect.bottom, dest_rect.right, dest_rect.bottom);

		fill(*m_shroud_mask, fill_rect, 0);
		dest_rect.bottom = map_rect.bottom;
	}
	if (m_team_view == k_team_view_nothing)
	{
		fill(*m_shroud_mask, dest_rect, k_opaque_alpha);
		return;
	}
	enumerate_tile_points_within_screen_rect(t_draw_terrain_map_adapter(*this), m_view_level, dest_rect + offset, dest_rect.top_left(),
	                                         t_draw_tile_shroud_mask_func(*m_shroud_mask, m_map, m_team_view));
	if (rect.top + m_view_pos.y < 0)
	{
		int start_column = (dest_rect.left + offset.x) / k_margin_column_width;
		int stop_column = (dest_rect.right + offset.x + k_margin_column_width - 1) / k_margin_column_width;

		for (int column = start_column; column < stop_column; column++)
			draw_top_margin_column_shroud_mask(column, dest_rect, offset);
	}
	if (rect.bottom + m_view_pos.y > m_map.get_view_size().y - k_max_tile_height)
	{
		int start_column = (dest_rect.left + offset.x) / k_margin_column_width;
		int stop_column = (dest_rect.right + offset.x + k_margin_column_width - 1) / k_margin_column_width;

		for (int column = start_column; column < stop_column; column++)
			draw_bottom_margin_column_shroud_mask(column, dest_rect, offset);
	}
}

VA(0x007813d0, 0x1a6)
void t_map_renderer::t_impl::draw_top_edge(t_screen_rect const& original_rect, t_screen_rect const& view_rect)
{
	assert(original_rect.top < view_rect.top);
	assert(original_rect.width() > 0);

	t_screen_rect rect = original_rect;

	if (rect.bottom > view_rect.top)
		rect.bottom = view_rect.top;
	if (rect.left < view_rect.left)
	{
		draw_top_left_edge(rect, view_rect);
		rect.left = view_rect.left;
		if (rect.width() <= 0)
			return;
	}
	if (rect.right > view_rect.right)
	{
		draw_top_right_edge(rect, view_rect);
		rect.right = view_rect.right;
		if (rect.width() <= 0)
			return;
	}

	t_bitmap_layer const& layer = m_border_frame.get_top();
	int                   height = layer.get_height();

	if (rect.top < view_rect.top - height)
	{
		t_screen_rect fill_rect = rect;

		if (fill_rect.bottom > view_rect.top - height)
			fill_rect.bottom = view_rect.top - height;
		fill(*m_back_buffer, fill_rect, k_black);
		rect.top = fill_rect.bottom;
		if (rect.height() < 0)
			return;
	}
	assert(rect.height() <= height);

	int           width = layer.get_width();
	int           left = (rect.left - view_rect.left) / width * width + view_rect.left;
	int           right = left + width;
	t_screen_rect draw_rect(rect.left, rect.top, right, rect.bottom);

	assert(draw_rect.left - left >= 0);

	int source_top = rect.top - (view_rect.top - height);

	// Chosen for the match, not proven: `end` and the first `false`, see draw_bottom_edge.
	for (;;)
	{
		int  end = rect.right;
		bool is_last = false;

		if (draw_rect.right >= end)
		{
			draw_rect.right = end;
			is_last = true;
		}
		else
			is_last = false;
		layer.draw_to(t_screen_rect(t_screen_point(draw_rect.left - left, source_top), draw_rect.size()), *m_back_buffer,
		              draw_rect.top_left());
		if (is_last)
			break;
		left = draw_rect.right;
		draw_rect.left = draw_rect.right;
		draw_rect.right += width;
	}
}

VA(0x00781580, 0x16b)
void t_map_renderer::t_impl::draw_top_left_edge(t_screen_rect const& original_rect, t_screen_rect const& view_rect)
{
	assert(original_rect.left < view_rect.left);
	assert(original_rect.top < view_rect.top);

	t_screen_rect rect = original_rect;

	if (rect.right > view_rect.left)
		rect.right = view_rect.left;

	t_bitmap_layer const& layer = m_border_frame.get_top_left();
	int                   height = layer.get_height();

	if (rect.top < view_rect.top - height)
	{
		t_screen_rect fill_rect = rect;

		if (fill_rect.bottom > view_rect.top - height)
			fill_rect.bottom = view_rect.top - height;
		fill(*m_back_buffer, fill_rect, k_black);
		rect.top = fill_rect.bottom;
		if (rect.height() <= 0)
			return;
	}

	int width = layer.get_width();

	if (rect.left < view_rect.left - width)
	{
		t_screen_rect fill_rect = rect;

		if (fill_rect.right > view_rect.left - width)
			fill_rect.right = view_rect.left - width;
		fill(*m_back_buffer, fill_rect, k_black);
		rect.left = fill_rect.right;
		if (rect.width() <= 0)
			return;
	}
	assert(rect.height() <= height);
	assert(rect.width() <= width);

	t_screen_rect source_rect = rect;

	source_rect -= view_rect.top_left() - t_screen_point(width, height);
	layer.draw_to(source_rect, *m_back_buffer, rect.top_left());
}

void t_map_renderer::t_impl::draw_passability(t_screen_rect const& rect)
{
	enumerate_tile_points_within_screen_rect(t_draw_terrain_map_adapter(*this), m_view_level, rect + m_view_pos, rect.top_left(),
	                                         t_draw_tile_passability_func(m_map, *m_back_buffer));
}

VA(0x00781780, 0xca)
void t_map_renderer::t_impl::draw_tile_colors(t_screen_rect const& rect)
{
	enumerate_tile_points_within_screen_rect(t_draw_terrain_map_adapter(*this), m_view_level, rect + m_view_pos, rect.top_left(),
	                                         t_draw_tile_color_func(m_map, *m_obstacle_brush_layer_map, *m_back_buffer));
}

VA(0x00781850, 0x1eb)
void t_map_renderer::t_impl::draw_top_margin_column(t_screen_rect const& rect, int column)
{
	t_internal_map_data const& internal_map_data = get_internal_map_data();
	int                        left_height = internal_map_data.get_top_margin_point_height(m_view_level, column);
	int                        right_height = internal_map_data.get_top_margin_point_height(m_view_level, column + 1);
	t_screen_rect              column_rect;

	column_rect.left = column * k_margin_column_width;
	column_rect.right = column_rect.left + k_margin_column_width;
	column_rect.top = -k_max_tile_height;
	column_rect.bottom = -(left_height > right_height ? left_height : right_height);
	column_rect -= m_view_pos;

	t_bitmap_layer const& layer = m_margin_texture.get_top();

	if (intersect(column_rect, rect))
	{
		t_screen_rect  visible_rect = intersection(column_rect, rect);
		t_screen_point offset = visible_rect.top_left() + m_view_pos;

		wrap_draw(*m_back_buffer, visible_rect.top_left(), layer, offset, visible_rect.size());
	}
	if (left_height == right_height)
		return;
	column_rect.top = column_rect.bottom;
	if (left_height > right_height)
		column_rect.bottom += left_height - right_height;
	else
		column_rect.bottom += right_height - left_height;

	t_screen_point offset = column_rect.top_left() + m_view_pos;

	if (left_height > right_height)
		wrap_draw_top_right(*m_back_buffer, column_rect, layer, offset, rect);
	else
		wrap_draw_top_left(*m_back_buffer, column_rect, layer, offset, rect);
}

VA(0x00781a40, 0x2e4)
void t_map_renderer::t_impl::draw_top_margin_column_shroud_mask(int column, t_screen_rect const& rect, t_screen_point const& offset)
{
	assert(m_team_view >= 0);

	t_internal_map_data const& internal_map_data = get_internal_map_data();
	int                        left_height = internal_map_data.get_top_margin_point_height(m_view_level, column);
	int                        right_height = internal_map_data.get_top_margin_point_height(m_view_level, column + 1);
	t_screen_rect              column_rect;

	column_rect.left = column * k_margin_column_width;
	column_rect.right = column_rect.left + k_margin_column_width;
	column_rect.top = -k_max_tile_height;
	column_rect.bottom = -(left_height > right_height ? right_height : left_height);
	column_rect -= offset;
	if (!intersect(column_rect, rect))
		return;

	t_level_map_point_2d        point(compute_top_margin_column_tile_point(m_map, column), m_view_level);
	bool                        left_half = (column & 1) == 0;
	t_bitmap_1d<unsigned char>& mask = get_margin_column_shroud_mask();

	draw_tile_half_horizontal_shroud_mask(m_map, m_team_view, point, left_half, mask);
	column_rect.bottom -= left_height > right_height ? left_height - right_height : right_height - left_height;
	if (intersect(column_rect, rect))
	{
		t_screen_rect visible_rect = intersection(column_rect, rect);

		bit_blt_horizontal_source(*m_shroud_mask, visible_rect.top_left(), mask, visible_rect.left - column_rect.left,
		                          visible_rect.size());
	}
	column_rect.top = column_rect.bottom;
	if (left_height > right_height)
	{
		column_rect.bottom += left_height - right_height;
		bit_blt_horizontal_source_top_right(*m_shroud_mask, column_rect, mask, 0, rect);
	}
	else
	{
		column_rect.bottom += right_height - left_height;
		bit_blt_horizontal_source_top_left(*m_shroud_mask, column_rect, mask, 0, rect);
	}
}

VA(0x00781d30, 0x15c)
void t_map_renderer::t_impl::draw_top_right_edge(t_screen_rect const& original_rect, t_screen_rect const& view_rect)
{
	assert(original_rect.right > view_rect.right);
	assert(original_rect.top < view_rect.top);

	t_screen_rect rect = original_rect;

	if (rect.left < view_rect.right)
		rect.left = view_rect.right;

	t_bitmap_layer const& layer = m_border_frame.get_top_right();
	int                   height = layer.get_height();

	if (rect.top < view_rect.top - height)
	{
		t_screen_rect fill_rect = rect;

		if (fill_rect.bottom > view_rect.top - height)
			fill_rect.bottom = view_rect.top - height;
		fill(*m_back_buffer, fill_rect, k_black);
		rect.top = fill_rect.bottom;
		if (rect.height() <= 0)
			return;
	}

	int width = layer.get_width();

	if (rect.right > view_rect.right + width)
	{
		t_screen_rect fill_rect = rect;

		if (fill_rect.left < view_rect.right + width)
			fill_rect.left = view_rect.right + width;
		fill(*m_back_buffer, fill_rect, k_black);
		rect.right = fill_rect.left;
		if (rect.width() <= 0)
			return;
	}
	assert(rect.height() <= height);
	assert(rect.width() <= width);

	t_screen_rect source_rect = rect;

	source_rect -= view_rect.top_right() - t_screen_point(0, height);
	layer.draw_to(source_rect, *m_back_buffer, rect.top_left());
}

VA(0x00781e90, 0x65)
t_screen_point t_map_renderer::t_impl::get_adv_object_screen_point(int object_id) const
{
	t_level_map_point_2d pos = m_map.get_object_pos(object_id);
	t_screen_point       point = m_map.get_screen_point(pos) - m_view_pos;

	point.y -= m_map.get_object_height(object_id);
	return point;
}

unsigned long t_map_renderer::t_impl::get_last_update_time(int object_id, t_abstract_adv_object const& object) const
{
	if (!object.animates() || m_animating_object_ids.find(object_id) == m_animating_object_ids.end())
		return 0;
	return m_last_update_time;
}

unsigned long t_map_renderer::t_impl::get_last_update_time(int object_id) const
{
	if (m_animating_object_ids.find(object_id) == m_animating_object_ids.end())
		return 0;
	return m_last_update_time;
}

// Dead in retail (never called): only the editor calls it. The objects were drawn at another
// height, so both places are drawn again.
void t_map_renderer::t_impl::invalidate(std::map<int, int> const& height_changes, t_clip_list& clip_list)
{
	if (m_team_view == k_team_view_nothing)
		return;

	t_screen_rect view_rect(0, 0, m_view_size.x, m_view_size.y);

	for (std::map<int, int>::const_iterator iterator = height_changes.begin(); iterator != height_changes.end(); ++iterator)
	{
		int                          object_id = iterator->first;
		t_abstract_adv_object const& object = m_map.get_object(object_id);

		if (!object.is_visible_to(m_team_view))
			continue;

		int            height_change = iterator->second;
		int            height = m_map.get_object_height(object_id);
		t_screen_point pos = m_map.get_screen_point(m_map.get_object_pos(object_id)) - m_view_pos;

		pos.y -= height;

		unsigned long time = get_last_update_time(object_id, object);
		t_screen_rect rect = object.get_rect(time) + pos;
		t_screen_rect shadow_rect = object.get_shadow_rect(time) + pos;

		if (intersect(rect, view_rect))
			clip_list += intersection(rect, view_rect);
		if (intersect(shadow_rect, view_rect))
			clip_list += intersection(shadow_rect, view_rect);
		rect.top += height_change;
		rect.bottom += height_change;
		shadow_rect.top += height_change;
		shadow_rect.bottom += height_change;
		if (intersect(rect, view_rect))
			clip_list += intersection(rect, view_rect);
		if (intersect(shadow_rect, view_rect))
			clip_list += intersection(shadow_rect, view_rect);
	}
}

VA(0x00781f00, 0x208)
void t_map_renderer::t_impl::invalidate_object(t_abstract_adv_object const& object, t_level_map_point_3d const& point,
                                               unsigned long time, t_clip_list& clip_list)
{
	assert(point.level == m_view_level);

	t_screen_rect  view_rect(0, 0, m_view_size.x, m_view_size.y);
	t_screen_point pos = m_map.get_screen_point(point) - m_view_pos;

	pos.y -= point.height;

	t_screen_rect rect = object.get_rect(time) + pos;

	if (intersect(rect, view_rect))
		clip_list += intersection(rect, view_rect);
	rect = object.get_shadow_rect(time) + pos;
	if (intersect(rect, view_rect))
		clip_list += intersection(rect, view_rect);
	if (m_view_passability)
	{
		t_vector_set<t_map_point_2d> const& points = build_map_rect_point_set(point, object.get_footprint().get_size());

		clip_list += build_clip_list(points);
	}
}

void t_map_renderer::t_impl::invalidate_object(int object_id, unsigned long time, t_clip_list& clip_list)
{
	t_level_map_point_2d pos = m_map.get_object_pos(object_id);

	if (pos.level != m_view_level)
		return;
	invalidate_object(m_map.get_object(object_id), t_level_map_point_3d(pos, m_map.get_object_height(object_id)), time, clip_list);
}

void t_map_renderer::t_impl::invalidate_object_if_visible(int object_id, unsigned long time, t_clip_list& clip_list)
{
	if (m_team_view == k_team_view_nothing)
		return;

	t_level_map_point_2d pos = m_map.get_object_pos(object_id);

	if (pos.level != m_view_level)
		return;

	t_abstract_adv_object const& object = m_map.get_object(object_id);

	if (object.is_visible_to(m_team_view))
		invalidate_object(object, t_level_map_point_3d(pos, m_map.get_object_height(object_id)), time, clip_list);
}

VA(0x00782110, 0x120)
void t_map_renderer::t_impl::on_adv_object_moved(int object_id)
{
	t_clip_list clip_list;

	record_if_animating(object_id);
	invalidate_object_if_visible(object_id, get_last_update_time(object_id), clip_list);
	dirty(clip_list);
}

// Dead in retail (never called): only the editor calls it.
void t_map_renderer::t_impl::on_adv_object_moved(int object_id, int level, t_vector_set<t_map_point_2d> const& points,
                                                 std::map<int, int> const& height_changes,
                                                 std::map<int, int> const& top_margin_changes,
                                                 std::map<int, int> const& bottom_margin_changes)
{
	t_clip_list clip_list;

	record_if_animating(object_id);
	invalidate_object_if_visible(object_id, get_last_update_time(object_id), clip_list);
	if (level == m_view_level)
	{
		reevaluate_animating_object_ids(height_changes);
		on_terrain_changed_helper(points, top_margin_changes, bottom_margin_changes, clip_list);
		invalidate(height_changes, clip_list);
	}
	dirty(clip_list);
}

VA(0x00782230, 0x120)
void t_map_renderer::t_impl::on_adv_object_placed(int object_id)
{
	t_clip_list clip_list;

	record_if_animating(object_id);
	invalidate_object_if_visible(object_id, get_last_update_time(object_id), clip_list);
	dirty(clip_list);
}

// Dead in retail (never called): only the editor calls it.
void t_map_renderer::t_impl::on_adv_object_placed(int object_id, int level, t_vector_set<t_map_point_2d> const& points,
                                                  std::map<int, int> const& height_changes,
                                                  std::map<int, int> const& top_margin_changes,
                                                  std::map<int, int> const& bottom_margin_changes)
{
	t_clip_list clip_list;

	record_if_animating(object_id);
	invalidate_object_if_visible(object_id, get_last_update_time(object_id), clip_list);
	if (level == m_view_level)
	{
		reevaluate_animating_object_ids(height_changes);
		on_terrain_changed_helper(points, top_margin_changes, bottom_margin_changes, clip_list);
		invalidate(height_changes, clip_list);
	}
	dirty(clip_list);
}

// on_removing_adv_object has done all while the object still stood there.
void t_map_renderer::t_impl::on_adv_object_removed(t_abstract_adv_object const& object, t_level_map_point_2d const& point)
{
}

// Draws again the objects that move, where they were and where they are now.
//
// Evidence: the debug build skips an image that need not be drawn with `continue`. How `pos` is
// initialized is one of several forms that give the function the length (4 to 11 tuples more than
// with `=`) that the Chinese edition proves.
VA(0x00782350, 0x4f9)
void t_map_renderer::t_impl::on_idle()
{
	unsigned long current_time = get_time();

	m_unknown_114.clear();

	t_screen_rect                     view_rect(t_screen_point(0, 0), m_view_size);
	t_vector_set<int>::const_iterator object_id = m_animating_object_ids.begin();
	t_vector_set<int>::const_iterator end_object_id = m_animating_object_ids.end();

	for (; object_id != end_object_id; ++object_id)
	{
		int                          id = *object_id;
		t_abstract_adv_object const& object = m_map.get_object(id);

		if (object.needs_redrawing(m_last_update_time, current_time))
		{
			t_screen_point pos(get_adv_object_screen_point(id));
			t_screen_rect  rect = object.get_shadow_rect(m_last_update_time) + pos;

			if (intersect(rect, view_rect))
				dirty(intersection(rect, view_rect));
			rect = object.get_shadow_rect(current_time) + pos;
			if (intersect(rect, view_rect))
				dirty(intersection(rect, view_rect));
		}

		int subimage_count = object.get_subimage_count();

		for (int i = 0; i < subimage_count; i++)
		{
			if (!object.subimage_needs_redrawing(i, m_last_update_time, current_time))
				continue;

			t_screen_point pos(get_adv_object_screen_point(id));
			t_screen_rect  rect = object.get_subimage_rect(i, m_last_update_time) + pos;

			if (intersect(rect, view_rect))
				dirty(intersection(rect, view_rect));
			rect = object.get_subimage_rect(i, current_time) + pos;
			if (intersect(rect, view_rect))
				dirty(intersection(rect, view_rect));
		}
	}
	m_last_update_time = current_time;
}

VA(0x00782850, 0x1a8)
void t_map_renderer::t_impl::on_moving_adv_object(int object_id)
{
	t_clip_list clip_list;

	invalidate_object_if_visible(object_id, get_last_update_time(object_id), clip_list);
	remove_animating_object_id(object_id);
	dirty(clip_list);
}

// Dead in retail (never called): only the editor calls it.
void t_map_renderer::t_impl::on_multiple_adv_objects_placed(t_vector_set<int> const& object_ids, int level,
                                                            t_vector_set<t_map_point_2d> const& points,
                                                            std::map<int, int> const&           top_margin_changes,
                                                            std::map<int, int> const&           bottom_margin_changes,
                                                            std::map<int, int> const&           height_changes)
{
	t_clip_list                       clip_list;
	t_vector_set<int>::const_iterator object_id;

	for (object_id = object_ids.begin(); object_id != object_ids.end(); ++object_id)
	{
		record_if_animating(*object_id);
		invalidate_object_if_visible(*object_id, get_last_update_time(*object_id), clip_list);
	}
	if (level == m_view_level)
	{
		reevaluate_animating_object_ids(height_changes);
		on_terrain_changed_helper(points, top_margin_changes, bottom_margin_changes, clip_list);
		invalidate(height_changes, clip_list);
	}
	dirty(clip_list);
}

// Dead in retail (never called): only the editor calls it.
void t_map_renderer::t_impl::on_multiple_adv_objects_removed()
{
}

VA(0x00782a00, 0x1a8)
void t_map_renderer::t_impl::on_removing_adv_object(int object_id)
{
	t_clip_list clip_list;

	invalidate_object_if_visible(object_id, get_last_update_time(object_id), clip_list);
	remove_animating_object_id(object_id);
	dirty(clip_list);
}

// Dead in retail (never called): only the editor calls it.
void t_map_renderer::t_impl::on_removing_multiple_adv_objects(t_vector_set<int> const& object_ids)
{
	t_vector_set<int>::const_iterator end_object_id = object_ids.end();
	t_vector_set<int>::const_iterator object_id = object_ids.begin();

	for (; object_id != end_object_id; ++object_id)
		on_removing_adv_object(*object_id);
}

// Dead in retail (never called): only the editor calls it.
void t_map_renderer::t_impl::on_rock_terrain_changed(int level, t_vector_set<t_map_point_2d> const& points,
                                                     t_vector_set<int> const& object_ids)
{
	t_clip_list                       clip_list;
	t_vector_set<int>::const_iterator end_object_id = object_ids.end();
	t_vector_set<int>::const_iterator object_id = object_ids.begin();

	for (; object_id != end_object_id; ++object_id)
	{
		record_if_animating(*object_id);
		invalidate_object_if_visible(*object_id, get_last_update_time(*object_id), clip_list);
	}
	if (level == m_view_level)
		refresh_terrain(points, clip_list);
	dirty(clip_list);
}

// Dead in retail (never called): only the editor calls it.
void t_map_renderer::t_impl::on_terrain_changed(int level, t_vector_set<t_map_point_2d> const& points,
                                                std::map<int, int> const& top_margin_changes,
                                                std::map<int, int> const& bottom_margin_changes)
{
	if (level != m_view_level)
		return;

	t_clip_list clip_list;

	on_terrain_changed_helper(points, top_margin_changes, bottom_margin_changes, clip_list);
	dirty(clip_list);
}

// Dead in retail (never called): only the editor calls it.
void t_map_renderer::t_impl::on_terrain_changed(int level, t_vector_set<t_map_point_2d> const& points,
                                                std::map<int, int> const& height_changes,
                                                std::map<int, int> const& top_margin_changes,
                                                std::map<int, int> const& bottom_margin_changes)
{
	if (level != m_view_level)
		return;
	reevaluate_animating_object_ids(height_changes);

	t_clip_list clip_list;

	on_terrain_changed_helper(points, top_margin_changes, bottom_margin_changes, clip_list);
	invalidate(height_changes, clip_list);
	dirty(clip_list);
}

// Dead in retail (never called): only the editor calls it. Where a margin grew,
// its new part is drawn too.
//
// Evidence: equal to the editor's 0x5d9b30. The debug build agrees up to `change` in both loops and
// has three more calls in front of the height, which are not found.
void t_map_renderer::t_impl::on_terrain_changed_helper(t_vector_set<t_map_point_2d> const& points,
                                                       std::map<int, int> const& top_margin_changes,
                                                       std::map<int, int> const& bottom_margin_changes, t_clip_list& clip_list)
{
	refresh_terrain(points, clip_list);

	t_internal_map_data const& internal_map_data = get_internal_map_data();
	t_screen_rect              view_rect(0, 0, m_view_size.x, m_view_size.y);
	t_screen_rect              column_rect;

	for (std::map<int, int>::const_iterator iterator = top_margin_changes.begin(); iterator != top_margin_changes.end(); ++iterator)
	{
		int column = iterator->first;

		column_rect.left = column * k_margin_column_width;

		int change = iterator->second;

		column_rect.left -= m_view_pos.x;
		if (column_rect.left >= view_rect.right)
			continue;
		column_rect.right = column_rect.left + k_margin_column_width;
		if (column_rect.right <= view_rect.left)
			continue;

		int height = internal_map_data.get_top_margin_column_height(m_view_level, column);

		column_rect.bottom = -height - m_view_pos.y;
		if (column_rect.bottom <= view_rect.top)
			continue;
		column_rect.top = column_rect.bottom + change;
		if (column_rect.top >= view_rect.bottom)
			continue;
		clip_list += intersection(column_rect, view_rect);
	}

	int map_height = m_map.get_view_size().y;

	for (iterator = bottom_margin_changes.begin(); iterator != bottom_margin_changes.end(); ++iterator)
	{
		int column = iterator->first;

		column_rect.left = column * k_margin_column_width;

		int change = iterator->second;

		column_rect.left -= m_view_pos.x;
		if (column_rect.left >= view_rect.right)
			continue;
		column_rect.right = column_rect.left + k_margin_column_width;
		if (column_rect.right <= view_rect.left)
			continue;

		int height = internal_map_data.get_bottom_margin_column_height(m_view_level, column);

		column_rect.top = map_height - height - m_view_pos.y;
		if (column_rect.top >= view_rect.bottom)
			continue;
		column_rect.bottom = column_rect.top + change;
		if (column_rect.bottom <= view_rect.top)
			continue;
		clip_list += intersection(column_rect, view_rect);
	}
}

VA(0x00782bb0, 0x132)
void t_map_renderer::t_impl::on_visibility_changed(int team, int level, t_vector_set<t_visibility_point> const& visibility_points,
                                                   t_vector_set<t_map_point_2d> const& shroud_points)
{
	assert(team >= 0); // the debug build has an assertion here; its condition is ours
	if (team != m_team_view || level != m_view_level)
		return;

	t_clip_list clip_list;

	build_clip_list_for_shroud(shroud_points).swap(clip_list);

	std::list<t_screen_rect>::const_iterator rect = clip_list.begin();
	std::list<t_screen_rect>::const_iterator end_rect = clip_list.end();

	for (; rect != end_rect; ++rect)
		update_shroud_mask(*rect);
	adjust_object_animation_for_shroud_change(shroud_points, clip_list);
	adjust_object_visibility_for_visibility_change(visibility_points, clip_list);
	dirty(clip_list);
}

// Adds the objects that move, if the rectangle shows a part of them or of their shadow and the team
// sees them now: what the darkness covers stands still.
//
// Evidence: this text has the size and the calls of the debug build, which wants the `||` at
// the head and another name for the second point, as well as the code of Complete, the Chinese
// edition, 2.2, 1.1, 1.0 and the campaign editor. These want 3 to 6 tuples more than with `=`
// everywhere. Chosen, not proven: that the parentheses stand at `pos`, as they do in on_idle,
// where the Chinese edition asks for them. At shadow_pos, map_view_size or visible_rect they
// fit all seven as well.
VA(0x00782cf0, 0x492)
void t_map_renderer::t_impl::record_animating_object_ids_in_rect(t_screen_rect const& rect)
{
	if (rect.width() <= 0 || rect.height() <= 0)
		return;

	t_screen_point map_view_size = m_map.get_view_size();
	t_screen_rect  map_rect(0, -k_max_tile_height, map_view_size.x, map_view_size.y);

	map_rect -= m_view_pos;
	if (!intersect(rect, map_rect))
		return;

	t_screen_rect visible_rect = intersection(rect, map_rect);

	visible_rect += m_view_pos;

	t_screen_rect cells(visible_rect.left >> k_view_cell_shift, visible_rect.top >> k_view_cell_shift,
	                    (visible_rect.right + (k_view_cell_size - 1)) >> k_view_cell_shift,
	                    (visible_rect.bottom + (k_view_cell_size - 1)) >> k_view_cell_shift);

	visible_rect -= m_view_pos;

	t_screen_point cell_point;

	for (cell_point.y = cells.top; cell_point.y < cells.bottom; cell_point.y++)
	{
		for (cell_point.x = cells.left; cell_point.x < cells.right; cell_point.x++)
		{
			t_adventure_map_view_cell const&                         cell = m_map.get_view_cell(m_view_level, cell_point);
			t_adventure_map_view_cell::t_object_subimage_info const* subimage = cell.object_subimage_begin();
			t_adventure_map_view_cell::t_object_subimage_info const* end_subimage = cell.object_subimage_end();

			for (; subimage != end_subimage; ++subimage)
			{
				int                          object_id = subimage->object_id;
				t_abstract_adv_object const& object = m_map.get_object(object_id);

				if (!object.animates() || is_under_fog_of_war(object_id))
					continue;

				t_screen_point pos(get_adv_object_screen_point(object_id));
				t_screen_rect  object_rect = pos + object.get_rect();

				if (intersect(object_rect, visible_rect))
					add_animating_object_id(object_id);
			}

			int const* shadow = cell.shadow_begin();
			int const* end_shadow = cell.shadow_end();

			for (; shadow != end_shadow; ++shadow)
			{
				int                          object_id = *shadow;
				t_abstract_adv_object const& object = m_map.get_object(object_id);

				if (!object.animates() || is_under_fog_of_war(object_id))
					continue;

				t_screen_point shadow_pos = get_adv_object_screen_point(object_id);
				t_screen_rect  shadow_rect = shadow_pos + object.get_shadow_rect();

				if (intersect(shadow_rect, visible_rect))
					add_animating_object_id(object_id);
			}
		}
	}
}

// Returns whether the object is new among those that move in the view.
VA(0x00783190, 0x1f3)
bool t_map_renderer::t_impl::record_if_animating(int object_id)
{
	t_level_map_point_2d object_pos = m_map.get_object_pos(object_id);

	if (object_pos.level != m_view_level)
		return false;

	t_abstract_adv_object const& object = m_map.get_object(object_id);

	if (!object.animates() || is_under_fog_of_war(object_id))
		return false;

	t_screen_rect  view_rect(t_screen_point(0, 0), m_view_size);
	t_screen_point pos = get_adv_object_screen_point(object_id);
	t_screen_rect  rect = pos + object.get_rect();

	if (intersect(rect, view_rect))
		return add_animating_object_id(object_id);
	rect = pos + object.get_shadow_rect();
	if (intersect(rect, view_rect))
		return add_animating_object_id(object_id);
	return false;
}

// Takes out the objects that the view has left behind.
VA(0x00783390, 0x186)
void t_map_renderer::t_impl::reevaluate_animating_object_ids()
{
	t_screen_rect                     view_rect(t_screen_point(0, 0), m_view_size);
	t_vector_set<int>::const_iterator object_id = m_animating_object_ids.begin();

	while (object_id != m_animating_object_ids.end())
	{
		int                          id = *object_id;
		t_abstract_adv_object const& object = m_map.get_object(id);
		t_screen_point               pos = get_adv_object_screen_point(id);
		bool                         is_outside = false;
		t_screen_rect                rect = pos + object.get_rect();

		if (!intersect(rect, view_rect))
		{
			rect = pos + object.get_shadow_rect();
			if (!intersect(rect, view_rect))
				is_outside = true;
		}
		if (is_outside)
			object_id = remove_animating_object_id(object_id);
		else
			++object_id;
	}
}

// Dead in retail (never called): only the editor calls it.
//
// Evidence: equal to the editor's 0x5da540. Without the test of the level it is equal to the debug
// build, too: Complete added that test.
void t_map_renderer::t_impl::reevaluate_animating_object_ids(std::map<int, int> const& height_changes)
{
	t_screen_rect                      view_rect(t_screen_point(0, 0), m_view_size);
	std::map<int, int>::const_iterator iterator = height_changes.begin();
	std::map<int, int>::const_iterator stop = height_changes.end();

	for (; iterator != stop; ++iterator)
	{
		int                          object_id = iterator->first;
		t_abstract_adv_object const& object = m_map.get_object(object_id);

		// Retail bug (editor only): the first object that does not move, or that the
		// darkness hides, ends the loop.
		if (!object.animates() || is_under_fog_of_war(object_id))
			return;

		t_screen_point pos = get_adv_object_screen_point(object_id);
		bool           is_inside = false;

		if (m_map.get_object_pos(object_id).level == m_view_level)
		{
			t_screen_rect rect = pos + object.get_rect();

			if (intersect(rect, view_rect))
				is_inside = true;
			else
			{
				rect = pos + object.get_shadow_rect();
				if (intersect(rect, view_rect))
					is_inside = true;
			}
		}
		if (is_inside)
			add_animating_object_id(object_id);
		else
			remove_animating_object_id(object_id);
	}
}

// Dead in retail (never called): only the editor calls it.
void t_map_renderer::t_impl::refresh_terrain(t_clip_list const& clip_list)
{
	if (!clip_list.empty())
	{
		for (std::list<t_screen_rect>::const_iterator rect = clip_list.begin(); rect != clip_list.end(); ++rect)
		{
			update_terrain_buffer(*rect);
			update_shroud_mask(*rect);
		}
	}
}

// Dead in retail (never called): only the editor calls it.
void t_map_renderer::t_impl::refresh_terrain(t_vector_set<t_map_point_2d> const& points, t_clip_list& clip_list)
{
	t_clip_list terrain_clip_list;

	build_clip_list(points).swap(terrain_clip_list);
	refresh_terrain(terrain_clip_list);
	if (clip_list.empty())
		clip_list.swap(terrain_clip_list);
	else
		clip_list += terrain_clip_list;
}

void t_map_renderer::t_impl::remove_animating_object_id(int object_id)
{
	bool was_empty = m_animating_object_ids.empty();

	m_animating_object_ids.erase(object_id);
	if (!was_empty && m_animating_object_ids.empty() && is_active())
		suspend_idle_processing();
}

t_vector_set<int>::const_iterator t_map_renderer::t_impl::remove_animating_object_id(t_vector_set<int>::const_iterator object_id)
{
	bool was_empty = m_animating_object_ids.empty();

	object_id = m_animating_object_ids.erase(object_id);
	if (!was_empty && m_animating_object_ids.empty() && is_active())
		suspend_idle_processing();
	return object_id;
}

// Computes the darkness of a part of the view, in each of the four parts of the mask at m_origin.
VA(0x00783520, 0x2e6)
void t_map_renderer::t_impl::update_shroud_mask(t_screen_rect const& rect)
{
	if (m_team_view < 0 || rect.width() == 0 || rect.height() == 0)
		return;

	t_screen_rect part;

	part.left = 0;
	part.top = 0;
	part.right = m_view_size.x - m_origin.x;
	part.bottom = m_view_size.y - m_origin.y;
	if (intersect(part, rect))
	{
		t_screen_rect visible_rect = intersection(part, rect);

		draw_to_shroud_mask(visible_rect, visible_rect.top_left() + m_origin);
	}
	part.left = part.right;
	part.right = m_view_size.x;
	if (intersect(part, rect))
	{
		t_screen_rect  visible_rect = intersection(part, rect);
		t_screen_point dest_point = visible_rect.top_left() + m_origin;

		dest_point.x -= m_view_size.x;
		draw_to_shroud_mask(visible_rect, dest_point);
	}
	part.left = 0;
	part.right = m_view_size.x - m_origin.x;
	part.top = part.bottom;
	part.bottom = m_view_size.y;
	if (intersect(part, rect))
	{
		t_screen_rect  visible_rect = intersection(part, rect);
		t_screen_point dest_point = visible_rect.top_left() + m_origin;

		dest_point.y -= m_view_size.y;
		draw_to_shroud_mask(visible_rect, dest_point);
	}
	part.left = part.right;
	part.right = m_view_size.x;
	if (intersect(part, rect))
	{
		t_screen_rect visible_rect = intersection(part, rect);

		draw_to_shroud_mask(visible_rect, visible_rect.top_left() + m_origin - m_view_size);
	}
}

// Draws the ground of a part of the view, in each of the four parts of its buffer at m_origin.
VA(0x00783810, 0x44b)
void t_map_renderer::t_impl::update_terrain_buffer(t_screen_rect const& rect)
{
	if (rect.width() == 0 || rect.height() == 0)
		return;
	assert(m_terrain_buffer.get() != NULL);

	t_screen_rect part;

	part.left = 0;
	part.top = 0;
	part.right = m_view_size.x - m_origin.x;
	part.bottom = m_view_size.y - m_origin.y;
	if (intersect(part, rect))
	{
		t_screen_rect visible_rect = intersection(part, rect);

		::draw_terrain(t_draw_terrain_map_adapter(*this), m_view_level, visible_rect + m_view_pos, *m_terrain_buffer,
		               visible_rect.top_left() + m_origin, m_view_grid);
	}
	part.left = part.right;
	part.right = m_view_size.x;
	if (intersect(part, rect))
	{
		t_screen_rect  visible_rect = intersection(part, rect);
		t_screen_point dest_point = visible_rect.top_left() + m_origin;

		dest_point.x -= m_view_size.x;
		::draw_terrain(t_draw_terrain_map_adapter(*this), m_view_level, visible_rect + m_view_pos, *m_terrain_buffer,
		               dest_point, m_view_grid);
	}
	part.left = 0;
	part.right = m_view_size.x - m_origin.x;
	part.top = part.bottom;
	part.bottom = m_view_size.y;
	if (intersect(part, rect))
	{
		t_screen_rect  visible_rect = intersection(part, rect);
		t_screen_point dest_point = visible_rect.top_left() + m_origin;

		dest_point.y -= m_view_size.y;
		::draw_terrain(t_draw_terrain_map_adapter(*this), m_view_level, visible_rect + m_view_pos, *m_terrain_buffer,
		               dest_point, m_view_grid);
	}
	part.left = part.right;
	part.right = m_view_size.x;
	if (intersect(part, rect))
	{
		t_screen_rect visible_rect = intersection(part, rect);

		::draw_terrain(t_draw_terrain_map_adapter(*this), m_view_level, visible_rect + m_view_pos, *m_terrain_buffer,
		               visible_rect.top_left() + m_origin - m_view_size, m_view_grid);
	}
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

		t_vector_set<t_map_renderer*>::const_iterator iterator;

		for (iterator = m_map_renderers.begin(); iterator != m_map_renderers.end(); ++iterator)
		{
			t_map_renderer::t_impl& impl = *(*iterator)->m_impl;

			impl.m_obstacle_brush_layer_map = NULL;
			impl.dirty(impl.build_clip_list(points));
		}
	}
}

void t_internal_map_data::on_adv_object_moved(int object_id)
{
	t_vector_set<t_map_renderer*>::const_iterator iterator;

	for (iterator = m_map_renderers.begin(); iterator != m_map_renderers.end(); ++iterator)
		(*iterator)->m_impl->on_adv_object_moved(object_id);
}

// Dead in retail (never called): only the editor calls it.
void t_internal_map_data::on_adv_object_moved(int object_id, int level, t_vector_set<t_map_point_2d> const& points,
                                              std::map<int, int> const& height_changes)
{
	std::map<int, int> top_margin_changes;
	std::map<int, int> bottom_margin_changes;

	on_terrain_changed_helper(level, points, top_margin_changes, bottom_margin_changes);

	t_vector_set<t_map_renderer*>::const_iterator iterator;

	for (iterator = m_map_renderers.begin(); iterator != m_map_renderers.end(); ++iterator)
		(*iterator)->m_impl->on_adv_object_moved(object_id, level, points, height_changes, top_margin_changes,
		                                          bottom_margin_changes);
}

void t_internal_map_data::on_adv_object_placed(int object_id)
{
	t_vector_set<t_map_renderer*>::const_iterator iterator;

	for (iterator = m_map_renderers.begin(); iterator != m_map_renderers.end(); ++iterator)
		(*iterator)->m_impl->on_adv_object_placed(object_id);
}

// Dead in retail (never called): only the editor calls it.
void t_internal_map_data::on_adv_object_placed(int object_id, int level, t_vector_set<t_map_point_2d> const& points,
                                               std::map<int, int> const& height_changes)
{
	std::map<int, int> top_margin_changes;
	std::map<int, int> bottom_margin_changes;

	on_terrain_changed_helper(level, points, top_margin_changes, bottom_margin_changes);

	t_vector_set<t_map_renderer*>::const_iterator iterator;

	for (iterator = m_map_renderers.begin(); iterator != m_map_renderers.end(); ++iterator)
		(*iterator)->m_impl->on_adv_object_placed(object_id, level, points, height_changes, top_margin_changes,
		                                           bottom_margin_changes);
}

void t_internal_map_data::on_adv_object_removed(t_abstract_adv_object const& object, t_level_map_point_2d const& point)
{
	t_vector_set<t_map_renderer*>::const_iterator iterator;

	for (iterator = m_map_renderers.begin(); iterator != m_map_renderers.end(); ++iterator)
		(*iterator)->m_impl->on_adv_object_removed(object, point);
}

void t_internal_map_data::on_moving_adv_object(int object_id)
{
	t_vector_set<t_map_renderer*>::const_iterator iterator;

	for (iterator = m_map_renderers.begin(); iterator != m_map_renderers.end(); ++iterator)
		(*iterator)->m_impl->on_moving_adv_object(object_id);
}

// Dead in retail (never called): only the editor calls it.
void t_internal_map_data::on_multiple_adv_objects_placed(t_vector_set<int> const&                           object_ids,
                                                         std::vector<t_vector_set<t_map_point_2d> > const& points,
                                                         std::map<int, int> const&                          height_changes)
{
	for (int level = 0; level < points.size(); level++)
	{
		std::map<int, int> top_margin_changes;
		std::map<int, int> bottom_margin_changes;

		on_terrain_changed_helper(level, points[level], top_margin_changes, bottom_margin_changes);

		t_vector_set<t_map_renderer*>::const_iterator iterator;

		for (iterator = m_map_renderers.begin(); iterator != m_map_renderers.end(); ++iterator)
			(*iterator)->m_impl->on_multiple_adv_objects_placed(object_ids, level, points[level], top_margin_changes,
			                                                    bottom_margin_changes, height_changes);
	}
}

// Dead in retail (never called): only the editor calls it.
void t_internal_map_data::on_multiple_adv_objects_removed()
{
	t_vector_set<t_map_renderer*>::const_iterator iterator;

	for (iterator = m_map_renderers.begin(); iterator != m_map_renderers.end(); ++iterator)
		(*iterator)->m_impl->on_multiple_adv_objects_removed();
}

void t_internal_map_data::on_removing_adv_object(int object_id)
{
	t_vector_set<t_map_renderer*>::const_iterator iterator;

	for (iterator = m_map_renderers.begin(); iterator != m_map_renderers.end(); ++iterator)
		(*iterator)->m_impl->on_removing_adv_object(object_id);
}

// Dead in retail (never called): only the editor calls it.
void t_internal_map_data::on_removing_multiple_adv_objects(t_vector_set<int> const& object_ids)
{
	t_vector_set<t_map_renderer*>::const_iterator iterator;

	for (iterator = m_map_renderers.begin(); iterator != m_map_renderers.end(); ++iterator)
		(*iterator)->m_impl->on_removing_multiple_adv_objects(object_ids);
}

// Dead in retail (never called): only the editor calls it.
void t_internal_map_data::on_rock_terrain_changed(int level, t_vector_set<t_map_point_2d> const& points,
                                                  t_vector_set<int> const& object_ids)
{
	t_vector_set<t_map_renderer*>::const_iterator iterator;

	for (iterator = m_map_renderers.begin(); iterator != m_map_renderers.end(); ++iterator)
		(*iterator)->m_impl->on_rock_terrain_changed(level, points, object_ids);
}

// Dead in retail (never called): only the editor calls it.
void t_internal_map_data::on_terrain_changed(int level, t_vector_set<t_map_point_2d> const& points)
{
	std::map<int, int> top_margin_changes;
	std::map<int, int> bottom_margin_changes;

	on_terrain_changed_helper(level, points, top_margin_changes, bottom_margin_changes);

	t_vector_set<t_map_renderer*>::const_iterator iterator;

	for (iterator = m_map_renderers.begin(); iterator != m_map_renderers.end(); ++iterator)
		(*iterator)->m_impl->on_terrain_changed(level, points, top_margin_changes, bottom_margin_changes);
}

// Dead in retail (never called): only the editor calls it.
void t_internal_map_data::on_terrain_changed(int level, t_vector_set<t_map_point_2d> const& points,
                                             std::map<int, int> const& height_changes)
{
	std::map<int, int> top_margin_changes;
	std::map<int, int> bottom_margin_changes;

	on_terrain_changed_helper(level, points, top_margin_changes, bottom_margin_changes);

	t_vector_set<t_map_renderer*>::const_iterator iterator;

	for (iterator = m_map_renderers.begin(); iterator != m_map_renderers.end(); ++iterator)
		(*iterator)->m_impl->on_terrain_changed(level, points, height_changes, top_margin_changes, bottom_margin_changes);
}

void t_internal_map_data::on_visibility_changed(int team, int level, t_vector_set<t_visibility_point> const& visibility_points,
                                                t_vector_set<t_map_point_2d> const& shroud_points)
{
	t_vector_set<t_map_renderer*>::const_iterator iterator;

	for (iterator = m_map_renderers.begin(); iterator != m_map_renderers.end(); ++iterator)
		(*iterator)->m_impl->on_visibility_changed(team, level, visibility_points, shroud_points);
}

// Dead in retail (never called): only the editor calls it.
void t_internal_map_data::refresh()
{
	compute_margin_point_heights();

	t_vector_set<t_map_renderer*>::const_iterator iterator;

	for (iterator = m_map_renderers.begin(); iterator != m_map_renderers.end(); ++iterator)
		(*iterator)->refresh();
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

	t_vector_set<t_map_renderer*>::const_iterator iterator;

	for (iterator = m_map_renderers.begin(); iterator != m_map_renderers.end(); ++iterator)
	{
		t_map_renderer::t_impl& impl = *(*iterator)->m_impl;

		impl.m_obstacle_brush_layer_map = m_obstacle_brush_layer_map;
		impl.dirty(impl.build_clip_list(points));
	}
}

VA(0x00783c60, 0x1eb)
void t_internal_map_data::set_num_levels(int level_count)
{
	m_metatile_map.reset(new t_adventure_metatile_map(m_adventure_map));

	int size = m_adventure_map.get_size();

	m_margin_point_heights.resize(level_count);
	for (int i = 0; i < level_count; i++)
	{
		std::vector<t_map_margin_point_heights>& point_heights = m_margin_point_heights[i];

		point_heights.resize(size + 1);
	}
	compute_margin_point_heights();
}

VA(0x00783e90, 0x66)
t_map_renderer::t_map_renderer(t_abstract_adventure_map const& adventure_map) : m_impl(new t_impl(*this, NULL, adventure_map))
{
}

VA(0x00783f20, 0x69)
t_map_renderer::t_map_renderer(t_map_renderer_client& client, t_abstract_adventure_map const& adventure_map)
	: m_impl(new t_impl(*this, &client, adventure_map))
{
}

VA(0x00783f90, 0x14)
t_map_renderer::~t_map_renderer()
{
}

// The number of the object that is drawn at the point, or k_no_object. In a margin, where there is
// no tile, the darkness itself tells whether the team has seen anything there.
VA(0x00783fb0, 0x261)
int t_map_renderer::adv_object_hit_test_helper(t_screen_point const& point, t_abstract_exclude_func const& is_excluded) const
{
	t_impl const& impl = *m_impl;

	if (impl.m_team_view == k_team_view_nothing)
		return k_no_object;
	if (impl.m_team_view >= 0)
	{
		t_tile_visibility visibility = k_tile_visible;

		assert(impl.m_shroud_mask.get() != NULL);

		t_map_point_2d map_point;

		if (tile_hit_test(point, map_point))
		{
			t_abstract_adventure_tile const& tile = impl.m_map.get_tile(t_level_map_point_2d(map_point, impl.m_view_level));

			visibility = tile.get_visibility(impl.m_team_view);
		}
		else
		{
			t_screen_point mask_point = point + impl.m_origin;
			t_screen_point mask_size(impl.m_shroud_mask->get_width(), impl.m_shroud_mask->get_height());

			if (mask_point.x >= mask_size.x)
				mask_point.x -= mask_size.x;
			if (mask_point.y >= mask_size.y)
				mask_point.y -= mask_size.y;
			if (impl.m_shroud_mask->advance_line(impl.m_shroud_mask->get_data_ptr(), mask_point.y)[mask_point.x]
			    >= k_opaque_alpha)
				visibility = k_tile_unexplored;
		}
		if (visibility == k_tile_unexplored)
			return k_no_object;
	}

	t_screen_point cell_point = (impl.m_view_pos + point) >> k_view_cell_shift;

	if (!impl.m_map.is_valid_view_cell(impl.m_view_level, cell_point))
		return k_no_object;

	t_adventure_map_view_cell const& cell = impl.m_map.get_view_cell(impl.m_view_level, cell_point);

	for (t_adventure_map_view_cell::t_const_reverse_iterator subimage = cell.object_subimage_rbegin();
	     subimage != cell.object_subimage_rend(); ++subimage)
	{
		int object_id = subimage->object_id;

		if (is_excluded(object_id))
			continue;

		t_abstract_adv_object const& object = impl.m_map.get_object(object_id);

		if (!object.is_visible_to(impl.m_team_view))
			continue;

		t_level_map_point_2d object_pos = impl.m_map.get_object_pos(object_id);
		t_screen_point       pos = impl.m_map.get_screen_point(object_pos) - impl.m_view_pos;

		pos.y -= impl.m_map.get_object_height(object_id);

		if (object.hit_test(impl.get_last_update_time(object_id, object), point - pos))
			return object_id;
	}
	return k_no_object;
}

// Dead in retail (never called): only the editor calls it. The point of the map that lies
// nearest to a point of the view.
t_screen_point t_map_renderer::clamp_to_map(t_screen_point const& point) const
{
	t_impl const&  impl = *m_impl;
	t_screen_point map_pos = point + impl.m_view_pos;
	t_screen_point map_view_size = impl.m_map.get_view_size();

	if (map_pos.x < 0)
		map_pos.x = 0;
	else if (map_pos.x >= map_view_size.x)
		map_pos.x = map_view_size.x - 1;

	t_internal_map_data const& internal_map_data = impl.get_internal_map_data();
	int                        limit = -internal_map_data.get_top_margin_height(impl.m_view_level, map_pos.x);

	if (map_pos.y < limit)
		map_pos.y = limit;
	else
	{
		limit = map_view_size.y - internal_map_data.get_bottom_margin_height(impl.m_view_level, map_pos.x);
		if (map_pos.y >= limit)
			map_pos.y = limit - 1;
	}
	return map_pos - impl.m_view_pos;
}

VA(0x00784220, 0xa)
int t_map_renderer::get_team_view() const
{
	t_impl const& impl = *m_impl;

	return impl.m_team_view;
}

VA(0x00784230, 0x1cc)
void t_map_renderer::set_team_view(int team)
{
	t_impl& impl = *m_impl;

	if (impl.m_team_view == team)
		return;
	if (impl.m_view_size.x > 0 && impl.m_view_size.y > 0)
	{
		impl.clear_animating_object_ids();

		std::swap(impl.m_team_view, team);

		t_screen_rect view_rect(t_screen_point(0, 0), impl.m_view_size);

		if (impl.m_team_view >= 0)
		{
			if (team < 0)
				impl.m_shroud_mask.reset(new t_memory_bitmap<unsigned char>(impl.m_view_size.x, impl.m_view_size.y));
			impl.update_shroud_mask(view_rect);
		}
		else if (team >= 0)
			impl.m_shroud_mask.reset();
		impl.record_animating_object_ids_in_rect(view_rect);
		impl.m_sorted_dirty_list.clear(view_rect);

		std::vector<t_screen_rect> rects(1, view_rect);

		on_rects_dirtied(rects);
	}
	else
		impl.m_team_view = team;
}

// Dead in retail (never called): only the editor calls it.
t_screen_rect t_map_renderer::get_adv_object_extent(int object_id) const
{
	t_impl const&                impl = *m_impl;
	t_abstract_adv_object const& object = impl.m_map.get_object(object_id);

	return object.get_rect() + impl.get_adv_object_screen_point(object_id);
}

// Dead in retail (never called): only the editor calls it.
t_abstract_adventure_map const& t_map_renderer::get_adventure_map() const
{
	return m_impl->m_map;
}

// Dead in retail (never called): only the editor calls it.
bool t_map_renderer::get_view_grid() const
{
	return m_impl->m_view_grid;
}

VA(0x00784400, 0x7)
int t_map_renderer::get_view_level() const
{
	return m_impl->m_view_level;
}

// Dead in retail (never called): only the editor calls it.
bool t_map_renderer::get_view_passability() const
{
	return m_impl->m_view_passability;
}

VA(0x00784410, 0x15)
t_screen_point t_map_renderer::get_view_pos() const
{
	return m_impl->m_view_pos;
}

VA(0x00784430, 0x15)
t_screen_point t_map_renderer::get_view_size() const
{
	return m_impl->m_view_size;
}

namespace
{
	VA(0x00784450, 0xc6)
	inline t_internal_map_data* get_internal_map_data_ptr(t_abstract_adventure_map const& adventure_map)
	{
		t_counted_ptr<t_internal_map_data_map>  internal_map_list = get_internal_map_list();
		t_internal_map_data_map::const_iterator internal_map = internal_map_list->find(&adventure_map);

		if (internal_map == internal_map_list->end())
			return NULL;
		return internal_map->second.get();
	}
}

// Dead in retail (never called): only the editor calls it.
void t_map_renderer::clear_obstacle_brush_layer_map(t_abstract_adventure_map const& adventure_map)
{
	t_internal_map_data* internal_map_data = get_internal_map_data_ptr(adventure_map);

	if (internal_map_data != NULL)
		internal_map_data->clear_obstacle_brush_layer_map();
}

// Dead in retail (never called): only the editor calls it.
void t_map_renderer::refresh(t_abstract_adventure_map const& adventure_map)
{
	t_internal_map_data* internal_map_data = get_internal_map_data_ptr(adventure_map);

	if (internal_map_data != NULL)
		internal_map_data->refresh();
}

VA(0x00784520, 0x3d)
void t_map_renderer::on_adv_object_moved(t_abstract_adventure_map const& adventure_map, int object_id)
{
	t_internal_map_data* internal_map_data = get_internal_map_data_ptr(adventure_map);

	if (internal_map_data != NULL)
		internal_map_data->on_adv_object_moved(object_id);
}

// Dead in retail (never called): only the editor calls it.
void t_map_renderer::on_adv_object_moved(t_abstract_adventure_map const& adventure_map, int object_id, int level,
                                         t_vector_set<t_map_point_2d> const& points, std::map<int, int> const& height_changes)
{
	t_internal_map_data* internal_map_data = get_internal_map_data_ptr(adventure_map);

	if (internal_map_data != NULL)
		internal_map_data->on_adv_object_moved(object_id, level, points, height_changes);
}

VA(0x00784560, 0x3d)
void t_map_renderer::on_adv_object_placed(t_abstract_adventure_map const& adventure_map, int object_id)
{
	t_internal_map_data* internal_map_data = get_internal_map_data_ptr(adventure_map);

	if (internal_map_data != NULL)
		internal_map_data->on_adv_object_placed(object_id);
}

// Dead in retail (never called): only the editor calls it.
void t_map_renderer::on_adv_object_placed(t_abstract_adventure_map const& adventure_map, int object_id, int level,
                                          t_vector_set<t_map_point_2d> const& points, std::map<int, int> const& height_changes)
{
	t_internal_map_data* internal_map_data = get_internal_map_data_ptr(adventure_map);

	if (internal_map_data != NULL)
		internal_map_data->on_adv_object_placed(object_id, level, points, height_changes);
}

VA(0x007845a0, 0x19)
void t_map_renderer::on_adv_object_removed(t_abstract_adventure_map const& adventure_map, t_abstract_adv_object const& object,
                                           t_level_map_point_2d const& point)
{
	t_internal_map_data* internal_map_data = get_internal_map_data_ptr(adventure_map);

	if (internal_map_data != NULL)
		internal_map_data->on_adv_object_removed(object, point);
}

VA(0x007845c0, 0x3d)
void t_map_renderer::on_moving_adv_object(t_abstract_adventure_map const& adventure_map, int object_id)
{
	t_internal_map_data* internal_map_data = get_internal_map_data_ptr(adventure_map);

	if (internal_map_data != NULL)
		internal_map_data->on_moving_adv_object(object_id);
}

// Dead in retail (never called): only the editor calls it.
void t_map_renderer::on_multiple_adv_objects_placed(t_abstract_adventure_map const& adventure_map,
                                                    t_vector_set<int> const&        object_ids,
                                                    std::vector<t_vector_set<t_map_point_2d> > const& points,
                                                    std::map<int, int> const&                          height_changes)
{
	t_internal_map_data* internal_map_data = get_internal_map_data_ptr(adventure_map);

	if (internal_map_data != NULL)
		internal_map_data->on_multiple_adv_objects_placed(object_ids, points, height_changes);
}

// Dead in retail (never called): only the editor calls it.
void t_map_renderer::on_multiple_adv_objects_removed(t_abstract_adventure_map const& adventure_map)
{
	t_internal_map_data* internal_map_data = get_internal_map_data_ptr(adventure_map);

	if (internal_map_data != NULL)
		internal_map_data->on_multiple_adv_objects_removed();
}

VA(0x00784600, 0x3d)
void t_map_renderer::on_removing_adv_object(t_abstract_adventure_map const& adventure_map, int object_id)
{
	t_internal_map_data* internal_map_data = get_internal_map_data_ptr(adventure_map);

	if (internal_map_data != NULL)
		internal_map_data->on_removing_adv_object(object_id);
}

// Dead in retail (never called): only the editor calls it.
void t_map_renderer::on_removing_multiple_adv_objects(t_abstract_adventure_map const& adventure_map,
                                                      t_vector_set<int> const& object_ids)
{
	t_internal_map_data* internal_map_data = get_internal_map_data_ptr(adventure_map);

	if (internal_map_data != NULL)
		internal_map_data->on_removing_multiple_adv_objects(object_ids);
}

// Dead in retail (never called): only the editor calls it.
void t_map_renderer::on_rock_terrain_changed(t_abstract_adventure_map const& adventure_map, int level,
                                             t_vector_set<t_map_point_2d> const& points, t_vector_set<int> const& object_ids)
{
	t_internal_map_data* internal_map_data = get_internal_map_data_ptr(adventure_map);

	if (internal_map_data != NULL)
		internal_map_data->on_rock_terrain_changed(level, points, object_ids);
}

// Dead in retail (never called): only the editor calls it.
void t_map_renderer::on_terrain_changed(t_abstract_adventure_map const& adventure_map, int level,
                                        t_vector_set<t_map_point_2d> const& points)
{
	t_internal_map_data* internal_map_data = get_internal_map_data_ptr(adventure_map);

	if (internal_map_data != NULL)
		internal_map_data->on_terrain_changed(level, points);
}

// Dead in retail (never called): only the editor calls it.
void t_map_renderer::on_terrain_changed(t_abstract_adventure_map const& adventure_map, int level,
                                        t_vector_set<t_map_point_2d> const& points, std::map<int, int> const& height_changes)
{
	t_internal_map_data* internal_map_data = get_internal_map_data_ptr(adventure_map);

	if (internal_map_data != NULL)
		internal_map_data->on_terrain_changed(level, points, height_changes);
}

VA(0x00784640, 0x4e)
void t_map_renderer::on_visibility_changed(t_abstract_adventure_map const& adventure_map, int team, int level,
                                           t_vector_set<t_visibility_point> const& visibility_points,
                                           t_vector_set<t_map_point_2d> const&     shroud_points)
{
	t_internal_map_data* internal_map_data = get_internal_map_data_ptr(adventure_map);

	if (internal_map_data != NULL)
		internal_map_data->on_visibility_changed(team, level, visibility_points, shroud_points);
}

// Dead in retail (never called): only the editor calls it.
void t_map_renderer::set_obstacle_brush_layer_map(t_abstract_adventure_map const& adventure_map,
                                                  t_obstacle_brush_layer_map const& layer_map)
{
	t_internal_map_data* internal_map_data = get_internal_map_data_ptr(adventure_map);

	if (internal_map_data != NULL)
		internal_map_data->set_obstacle_brush_layer_map(layer_map);
}

// Moves the picture and draws only what comes in at the edges, here for a view that
// goes to the right and down:
//
//      +-----------+----+
//      |           | c  |      c: the new columns, over the whole height
//      |  moved    | c  |      r: the new rows beside them
//      +-----------+ c  |
//      | r  r  r   | c  |
//      +-----------+----+
//
VA(0x00784690, 0x5ee)
void t_map_renderer::move_view(t_screen_point const& pos)
{
	t_impl& impl = *m_impl;

	if (pos == impl.m_view_pos)
		return;

	t_screen_point distance = pos - impl.m_view_pos;

	impl.m_view_pos = pos;
	on_view_moved(impl.m_view_level, impl.m_view_pos, impl.m_view_size);
	if (impl.m_view_size.x == 0 || impl.m_view_size.y == 0)
		return;
	if (distance.x >= impl.m_view_size.x || distance.x <= -impl.m_view_size.x || distance.y >= impl.m_view_size.y
	    || distance.y <= -impl.m_view_size.y)
	{
		impl.m_origin = t_screen_point(0, 0);

		t_screen_rect view_rect(0, 0, impl.m_view_size.x, impl.m_view_size.y);

		impl.update_terrain_buffer(view_rect);
		impl.update_shroud_mask(view_rect);
		impl.m_sorted_dirty_list.clear(view_rect);
		impl.clear_animating_object_ids();
		impl.record_animating_object_ids_in_rect(view_rect);
	}
	else
	{
		t_screen_rect view_rect(0, 0, impl.m_view_size.x, impl.m_view_size.y);

		scroll(*impl.m_back_buffer, view_rect, -distance);
		impl.m_sorted_dirty_list.offset(-distance);
		impl.m_sorted_dirty_list.intersect(view_rect);
		impl.reevaluate_animating_object_ids();
		impl.m_origin += distance;
		if (impl.m_origin.x < 0)
			impl.m_origin.x += impl.m_view_size.x;
		else if (impl.m_origin.x >= impl.m_view_size.x)
			impl.m_origin.x -= impl.m_view_size.x;
		if (impl.m_origin.y < 0)
			impl.m_origin.y += impl.m_view_size.y;
		else if (impl.m_origin.y >= impl.m_view_size.y)
			impl.m_origin.y -= impl.m_view_size.y;

		t_screen_rect new_columns;

		new_columns.top = 0;
		new_columns.bottom = impl.m_view_size.y;

		t_screen_rect new_rows;

		new_rows.left = 0;
		new_rows.right = impl.m_view_size.x;
		if (distance.x >= 0)
		{
			new_columns.left = impl.m_view_size.x - distance.x;
			new_columns.right = impl.m_view_size.x;
			new_rows.right = new_columns.left;
		}
		else
		{
			new_columns.left = 0;
			new_columns.right = -distance.x;
			new_rows.left = new_columns.right;
		}
		if (distance.y >= 0)
		{
			new_rows.top = impl.m_view_size.y - distance.y;
			new_rows.bottom = impl.m_view_size.y;
		}
		else
		{
			new_rows.top = 0;
			new_rows.bottom = -distance.y;
		}
		if (new_columns.width() > 0)
		{
			impl.update_terrain_buffer(new_columns);
			impl.update_shroud_mask(new_columns);
			impl.m_sorted_dirty_list.insert(new_columns, false);
			impl.record_animating_object_ids_in_rect(new_columns);
		}
		if (new_rows.height() > 0)
		{
			impl.update_terrain_buffer(new_rows);
			impl.update_shroud_mask(new_rows);
			impl.m_sorted_dirty_list.insert(new_rows, false);
			impl.record_animating_object_ids_in_rect(new_rows);
		}
	}

	std::vector<t_screen_rect> rects(1, t_screen_rect(0, 0, impl.m_view_size.x, impl.m_view_size.y));

	on_rects_dirtied(rects);
}

// The same for a new size too. What the old buffers hold of the new view is copied, from each of
// the four parts at m_origin, and the new buffers begin at their corner again. Then the columns and
// rows that the old view did not have are drawn, on up to four sides.
VA(0x00784c80, 0x14cf)
void t_map_renderer::move_view(t_screen_point const& pos, t_screen_point const& size)
{
	t_impl& impl = *m_impl;

	t_screen_rect view_rect(pos, size);

	impl.m_sorted_dirty_list.preallocate_quadtree_nodes(view_rect);
	if (size == impl.m_view_size)
	{
		move_view(pos);
		return;
	}

	t_screen_point old_pos = impl.m_view_pos;
	t_screen_point old_size = impl.m_view_size;

	impl.m_view_pos = pos;
	impl.m_view_size = size;
	on_view_moved(impl.m_view_level, impl.m_view_pos, impl.m_view_size);
	if (size.x > 0 && size.y > 0)
	{
		t_shared_ptr<t_abstract_bitmap<unsigned short> > back_buffer(impl.m_back_buffer);
		t_owned_ptr<t_memory_bitmap<unsigned short> >    terrain_buffer(new t_memory_bitmap<unsigned short>(size.x, size.y));
		t_owned_ptr<t_memory_bitmap<unsigned char> >     shroud_mask;

		if (impl.m_team_view >= 0)
			shroud_mask.reset(new t_memory_bitmap<unsigned char>(size.x, size.y));
		impl.m_back_buffer = create_back_buffer(size);
		assert(impl.m_back_buffer.get() != NULL);
		assert(impl.m_back_buffer->get_width() == size.x);
		assert(impl.m_back_buffer->get_height() == size.y);
		terrain_buffer.swap(impl.m_terrain_buffer);
		shroud_mask.swap(impl.m_shroud_mask);
		if (back_buffer.get() != NULL)
		{
			assert(terrain_buffer.get() != NULL);

			t_screen_rect new_view_rect(pos, size);
			t_screen_rect old_view_rect(old_pos, old_size);

			if (intersect(new_view_rect, old_view_rect))
			{
				t_screen_rect rect = intersection(new_view_rect, old_view_rect);

				bit_blt(*impl.m_back_buffer, rect.top_left() - pos, *back_buffer, rect.top_left() - old_pos, rect.size());
				impl.m_sorted_dirty_list.intersect(rect - old_pos);
				impl.m_sorted_dirty_list.offset(old_pos - pos);

				t_screen_rect part;

				part.left = old_view_rect.left;
				part.top = old_view_rect.top;
				part.right = old_view_rect.right - impl.m_origin.x;
				part.bottom = old_view_rect.bottom - impl.m_origin.y;
				if (intersect(new_view_rect, part))
				{
					rect = intersection(new_view_rect, part);

					t_screen_point dest_point = rect.top_left() - pos;
					t_screen_point source_point = rect.top_left() - old_pos + impl.m_origin;
					t_screen_point rect_size = rect.size();

					bit_blt(*impl.m_terrain_buffer, dest_point, *terrain_buffer, source_point, rect_size);
					if (impl.m_team_view >= 0)
						bit_blt(*impl.m_shroud_mask, dest_point, *shroud_mask, source_point, rect_size);
				}
				part.left = part.right;
				part.right = old_view_rect.right;
				if (intersect(new_view_rect, part))
				{
					rect = intersection(new_view_rect, part);

					t_screen_point dest_point = rect.top_left() - pos;
					t_screen_point source_point = rect.top_left() - old_pos + impl.m_origin - t_screen_point(old_size.x, 0);
					t_screen_point rect_size = rect.size();

					bit_blt(*impl.m_terrain_buffer, dest_point, *terrain_buffer, source_point, rect_size);
					if (impl.m_team_view >= 0)
						bit_blt(*impl.m_shroud_mask, dest_point, *shroud_mask, source_point, rect_size);
				}
				part.left = old_view_rect.left;
				part.right = old_view_rect.right - impl.m_origin.x;
				part.top = part.bottom;
				part.bottom = old_view_rect.bottom;
				if (intersect(new_view_rect, part))
				{
					rect = intersection(new_view_rect, part);

					t_screen_point dest_point = rect.top_left() - pos;
					t_screen_point source_point = rect.top_left() - old_pos + impl.m_origin - t_screen_point(0, old_size.y);
					t_screen_point rect_size = rect.size();

					bit_blt(*impl.m_terrain_buffer, dest_point, *terrain_buffer, source_point, rect_size);
					if (impl.m_team_view >= 0)
						bit_blt(*impl.m_shroud_mask, dest_point, *shroud_mask, source_point, rect_size);
				}
				part.left = part.right;
				part.right = old_view_rect.right;
				if (intersect(new_view_rect, part))
				{
					rect = intersection(new_view_rect, part);

					t_screen_point dest_point = rect.top_left() - pos;
					t_screen_point source_point = rect.top_left() - old_pos + impl.m_origin - old_size;
					t_screen_point rect_size = rect.size();

					bit_blt(*impl.m_terrain_buffer, dest_point, *terrain_buffer, source_point, rect_size);
					if (impl.m_team_view >= 0)
						bit_blt(*impl.m_shroud_mask, dest_point, *shroud_mask, source_point, rect_size);
				}
			}
		}
		else
			assert(terrain_buffer.get() == NULL);
		back_buffer = NULL;
		terrain_buffer.reset();
		shroud_mask.reset();
		impl.m_origin = t_screen_point(0, 0);
		impl.reevaluate_animating_object_ids();

		t_screen_rect new_columns;

		new_columns.top = 0;
		new_columns.bottom = size.y;

		t_screen_rect new_rows;

		new_rows.left = 0;
		new_rows.right = size.x;
		if (old_pos.x > pos.x)
		{
			new_columns.left = 0;
			new_columns.right = old_pos.x - pos.x;
			if (new_columns.right > size.x)
				new_columns.right = size.x;
			new_rows.left = new_columns.right;
			impl.update_terrain_buffer(new_columns);
			impl.update_shroud_mask(new_columns);
			impl.m_sorted_dirty_list.insert(new_columns, false);
			impl.record_animating_object_ids_in_rect(new_columns);
		}
		if (pos.x + size.x > old_pos.x + old_size.x)
		{
			new_columns.left = size.x - ((pos.x + size.x) - (old_pos.x + old_size.x));
			if (new_columns.left < 0)
				new_columns.left = 0;
			new_columns.right = size.x;
			new_rows.right = new_columns.left;
			impl.update_terrain_buffer(new_columns);
			impl.update_shroud_mask(new_columns);
			impl.m_sorted_dirty_list.insert(new_columns, false);
			impl.record_animating_object_ids_in_rect(new_columns);
		}
		if (old_pos.y > pos.y)
		{
			new_rows.top = 0;
			new_rows.bottom = old_pos.y - pos.y;
			if (new_rows.bottom > size.y)
				new_rows.bottom = size.y;
			impl.update_terrain_buffer(new_rows);
			impl.update_shroud_mask(new_rows);
			impl.m_sorted_dirty_list.insert(new_rows, false);
			impl.record_animating_object_ids_in_rect(new_rows);
		}
		if (pos.y + size.y > old_pos.y + old_size.y)
		{
			new_rows.top = size.y - ((pos.y + size.y) - (old_pos.y + old_size.y));
			if (new_rows.top < 0)
				new_rows.top = 0;
			new_rows.bottom = size.y;
			impl.update_terrain_buffer(new_rows);
			impl.update_shroud_mask(new_rows);
			impl.m_sorted_dirty_list.insert(new_rows, false);
			impl.record_animating_object_ids_in_rect(new_rows);
		}

		std::vector<t_screen_rect> rects(1, t_screen_rect(0, 0, impl.m_view_size.x, impl.m_view_size.y));

		on_rects_dirtied(rects);
	}
	else
	{
		impl.m_back_buffer = NULL;
		impl.m_terrain_buffer.reset();
		impl.m_shroud_mask.reset();
		impl.clear_animating_object_ids();
	}
}

VA(0x00786150, 0x138)
void t_map_renderer::refresh()
{
	t_impl& impl = *m_impl;

	if (impl.m_view_size.x <= 0 || impl.m_view_size.y <= 0)
		return;

	t_screen_rect view_rect(t_screen_point(0, 0), impl.m_view_size);

	impl.update_terrain_buffer(view_rect);
	impl.update_shroud_mask(view_rect);
	impl.m_sorted_dirty_list.insert(view_rect, false);
	impl.clear_animating_object_ids();
	impl.record_animating_object_ids_in_rect(t_screen_rect(0, 0, impl.m_view_size.x, impl.m_view_size.y));

	std::vector<t_screen_rect> rects(1, view_rect);

	on_rects_dirtied(rects);
}

// Dead in retail (never called): only the editor calls it.
void t_map_renderer::set_num_levels(int level_count)
{
	t_internal_map_data* internal_map_data = get_internal_map_data_ptr(get_adventure_map());

	if (internal_map_data != NULL)
		internal_map_data->set_num_levels(level_count);
}

// Dead in retail (never called): only the editor calls it.
void t_map_renderer::set_view_grid(bool view_grid)
{
	t_impl& impl = *m_impl;

	if (view_grid == impl.m_view_grid)
		return;
	impl.m_view_grid = view_grid;
	refresh();
}

VA(0x00786290, 0xa9)
void t_map_renderer::set_view_level(int level)
{
	t_impl& impl = *m_impl;

	assert(level >= 0 && level < impl.m_map.get_num_levels());
	if (level == impl.m_view_level)
		return;
	impl.m_view_level = level;
	impl.clear_animating_object_ids();
	impl.record_animating_object_ids_in_rect(t_screen_rect(0, 0, impl.m_view_size.x, impl.m_view_size.y));
	on_view_moved(impl.m_view_level, impl.m_view_pos, impl.m_view_size);
	refresh();
}

// Dead in retail (never called): only the editor calls it.
void t_map_renderer::set_view_passability(bool view_passability)
{
	t_impl& impl = *m_impl;

	if (view_passability == impl.m_view_passability)
		return;
	impl.m_view_passability = view_passability;
	refresh();
}

// Dead in retail (never called): only the editor calls it.
//
// Each tile has 16 by 16 subtiles, and the low bits of the result tell the subtile. The point is
// looked up on a level tile:
//
//        /\            top edge of the tile at the column of the point, where the heights of
//       /| \           its corners put it
//       \| /           y, from there to the lower edge
//        \/
//
// Evidence: equal to the editor's 0x5deb40, and with the calls and distances of the debug build but
// for one assert behind `y`: 28 bytes for its condition, as two tests against constants and two
// against locals take. Its text is not known.
bool t_map_renderer::subtile_hit_test(t_screen_point const& point, t_map_point_2d& map_point) const
{
	static int const k_subtile_shift = 4;
	static int const k_subtile_count = 1 << k_subtile_shift;

	t_impl const&  impl = *m_impl;
	t_map_point_2d tile_point;

	if (!tile_hit_test(point, tile_point))
		return false;

	t_quad<t_abstract_adventure_tile_vertex const&> vertices
		= impl.m_map.get_tile_vertex_quad(t_level_map_point_2d(tile_point, impl.m_view_level));
	t_screen_point                                  pos = point + impl.m_view_pos - impl.m_map.get_screen_point(tile_point);

	int top_y = -vertices.top.get_height();
	int bottom_y = k_adventure_tile_height - vertices.bottom.get_height();
	int side_x;
	int side_height;

	if (pos.x >= 0)
	{
		side_x = pos.x;
		side_height = vertices.right.get_height();
	}
	else
	{
		side_x = -pos.x - 1;
		side_height = vertices.left.get_height();
	}

	int side_y = k_adventure_tile_height / 2 - side_height;
	int level_top_y = side_x * (k_adventure_tile_height / 2) / (k_adventure_tile_width / 2);
	int tile_top_y = (side_y - top_y) * side_x / (k_adventure_tile_width / 2) + top_y;
	int tile_bottom_y
		= (bottom_y - side_y) * (k_adventure_tile_width / 2 - 1 - side_x) / (k_adventure_tile_width / 2) + side_y;
	int y = pos.y - tile_top_y;

	pos.y = y * (k_adventure_tile_height - 1 - level_top_y * 2) / (tile_bottom_y - tile_top_y) + level_top_y;
	pos.x += k_adventure_tile_width / 2;

	t_map_point_2d subtile_point
		= convert_screen_point_to_map(pos, k_adventure_tile_height / k_subtile_count, k_tile_size, k_subtile_count);

	assert(subtile_point.column >= 0 && subtile_point.column < k_subtile_count);
	assert(subtile_point.row >= 0 && subtile_point.row < k_subtile_count);

	map_point = (tile_point << k_subtile_shift) | subtile_point;
	return true;
}

// The tile that is drawn at the point of the view. False outside of the map.
//
// Evidence: behind the last get_height the debug build has nine bytes more than the rest of
// this loop needs, as many as one `+=` with a number, and no release has code for them. So a
// statement stands there whose result nobody reads. The last line of the loop in both arms
// would fit the debug build, too, but gives all releases other code. Chosen, not proven: that
// the statement moves y.
VA(0x00786340, 0x2da)
bool t_map_renderer::tile_hit_test(t_screen_point const& point, t_map_point_2d& map_point) const
{
	t_impl const&  impl = *m_impl;
	t_screen_point map_pos = point + impl.m_view_pos;

	if (map_pos.x < 0 || map_pos.y < -k_max_tile_height)
		return false;

	t_screen_point map_view_size = impl.m_map.get_view_size();

	if (map_pos.x >= map_view_size.x || map_pos.y >= map_view_size.y)
		return false;
	if (map_pos.y < 0 && map_pos.y < -impl.get_internal_map_data().get_top_margin_height(impl.m_view_level, map_pos.x))
		return false;

	int bottom_y = map_view_size.y - k_max_tile_height;

	if (map_pos.y >= bottom_y
	    && map_pos.y
	           >= map_view_size.y - impl.get_internal_map_data().get_bottom_margin_height(impl.m_view_level, map_pos.x))
		return false;

	int            y = map_pos.y < 0 ? 0 : map_pos.y;
	t_map_point_2d tile_point = impl.m_map.get_map_point(t_screen_point(map_pos.x, y));
	t_screen_point tile_pos = impl.m_map.get_screen_point(tile_point) - impl.m_view_pos;
	t_map_point_2d vertex_point = tile_point;
	int            half_width = k_adventure_tile_width / 2;
	int            x;

	// From here on tile after tile below, until the point lies above the lower edge.
	if (point.x >= tile_pos.x)
	{
		x = k_adventure_tile_width / 2 - 1 - point.x + tile_pos.x;
		vertex_point.column++;
	}
	else
	{
		x = point.x - tile_pos.x + half_width;
		vertex_point.row++;
	}

	int side_y = tile_pos.y
	             - impl.m_map.get_tile_vertex(t_level_map_point_2d(vertex_point, impl.m_view_level)).get_height()
	             + k_adventure_tile_height / 2;

	while (true)
	{
		int next_side_y = tile_pos.y
		               - impl.m_map
		                     .get_tile_vertex(t_level_map_point_2d(tile_point + t_map_point_2d(1, 1), impl.m_view_level))
		                     .get_height()
		               + k_adventure_tile_height;

		if ((next_side_y - side_y) * x / half_width + side_y > point.y)
		{
			map_point = tile_point;
			return true;
		}
		x = half_width - 1 - x;
		side_y = next_side_y;
		if (point.x >= tile_pos.x)
		{
			tile_point.column++;
			tile_pos.x += half_width;
		}
		else
		{
			tile_point.row++;
			tile_pos.x -= half_width;
		}
		tile_pos.y += k_adventure_tile_height / 2;
		y += k_adventure_tile_height / 2; // Dead in retail (never read)
	}
}

VA(0x00786620, 0x25)
t_shared_ptr<t_abstract_bitmap<unsigned short> > t_map_renderer::create_back_buffer(t_screen_point const& size)
{
	t_impl& impl = *m_impl;

	assert(impl.m_client != NULL);
	return impl.m_client->create_back_buffer(size);
}

VA(0x00786650, 0x13)
void t_map_renderer::on_rects_dirtied(std::vector<t_screen_rect> const& rects)
{
	t_impl& impl = *m_impl;

	assert(impl.m_client != NULL);
	impl.m_client->on_rects_dirtied(rects);
}

VA(0x00786670, 0x1d)
void t_map_renderer::on_view_moved(int level, t_screen_point const& pos, t_screen_point const& size)
{
	t_impl& impl = *m_impl;

	assert(impl.m_client != NULL);
	impl.m_client->on_view_moved(level, pos, size);
}

VA(0x00786690, 0x42)
void t_map_renderer::enable_animation(bool enable)
{
	m_impl->enable_animation(enable);
}

VA(0x007866e0, 0xd7)
void t_map_renderer::update(t_screen_rect const& rect)
{
	t_impl&                  impl = *m_impl;
	std::list<t_screen_rect> rects;

	impl.m_sorted_dirty_list.intersect(rect, rects);

	std::list<t_screen_rect>::const_iterator iterator = rects.begin();
	std::list<t_screen_rect>::const_iterator stop = rects.end();

	for (; iterator != stop; ++iterator)
		impl.draw_map(*iterator);
	impl.m_sorted_dirty_list.remove(rect);
}

VA(0x007867c0, 0x22)
t_map_point_2d t_map_renderer::get_map_point(t_screen_point const& point) const
{
	return m_impl->m_map.get_map_point(point);
}
