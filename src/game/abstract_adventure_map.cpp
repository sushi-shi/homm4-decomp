#include "precompiled.h"

#include "abstract_adventure_map.h"

#include <algorithm>
#include <assert.h>

#include "abstract_adv_object.h"
#include "elements_of.h"
#include "external_string.h"
#include "adv_object_model.h"
#include "isometric_map.h"
#include "static_vector.h"
#include "tile_height.h"
#include "tile_size.h"
#include "transition_coordinates.h"
#include "transition_mask.h"
#include "transitions.h"

static t_external_string const k_default_map_name("default_map_name.misc");

namespace
{
	// The first row of cells lies above the view, because high ground lifts an
	// object over its edge.
	i32 const k_view_cell_top = -k_max_tile_height / k_view_cell_size - 1;

	struct t_object_info
	{
		t_object_info()
			: height(0), placement_num(0)
		{
		}

		i32      height; // of the ground below it
		u32 placement_num;
	};

	// The objects in blocks of 64, and the blocks in blocks of 64, so that a copy of a map shares
	// all but what has changed.
	class t_object_info_array
	{
	public:
		t_object_info_array()
			: m_count(0)
		{
		}

		t_object_info&       append_new();
		t_object_info&       get(i32 index);
		t_object_info const& get(i32 index) const;
		i32                  get_count() const
		{
			return m_count;
		}

		t_object_info& operator[](i32 index)
		{
			return get(index);
		}
		t_object_info const& operator[](i32 index) const
		{
			return get(index);
		}

	private:
		enum
		{
			k_level_1_shift = 12,
			k_level_1_mask = 0xfff,
			k_level_2_shift = 6,
			k_level_2_mask = 0x3f
		};

		class t_obj_info_vector_ptr : public t_copy_on_write_ptr<std::vector<t_object_info> >
		{
		};
		class t_obj_info_vector_ptr_vector_ptr : public t_copy_on_write_ptr<std::vector<t_obj_info_vector_ptr> >
		{
		};

		class t_obj_info_vector_ptr_vector_ptr_vector_ptr : public t_copy_on_write_ptr<std::vector<t_obj_info_vector_ptr_vector_ptr> >
		{
		};

		i32                                         m_count;
		t_obj_info_vector_ptr_vector_ptr_vector_ptr m_infos;
	};

	t_object_info& t_object_info_array::get(i32 index)
	{
		t_obj_info_vector_ptr_vector_ptr& level_1 = (*m_infos)[index >> k_level_1_shift];

		index &= k_level_1_mask;

		t_obj_info_vector_ptr& level_2 = (*level_1)[index >> k_level_2_shift];

		index &= k_level_2_mask;
		return (*level_2)[index];
	}

	t_object_info const& t_object_info_array::get(i32 index) const
	{
		t_obj_info_vector_ptr_vector_ptr const& level_1 = (*m_infos)[index >> k_level_1_shift];

		index &= k_level_1_mask;

		t_obj_info_vector_ptr const& level_2 = (*level_1)[index >> k_level_2_shift];

		index &= k_level_2_mask;
		return (*level_2)[index];
	}

	t_object_info& t_object_info_array::append_new()
	{
		std::vector<t_obj_info_vector_ptr_vector_ptr>& level_1 = *m_infos;
		std::vector<t_object_info>*                    infos;

		if ((m_count & k_level_1_mask) != 0)
		{
			std::vector<t_obj_info_vector_ptr>& level_2 = *level_1.back();

			if ((m_count & k_level_2_mask) == 0)
				level_2.push_back(t_obj_info_vector_ptr());
			infos = level_2.back().get();
		}
		else
		{
			level_1.push_back(t_obj_info_vector_ptr_vector_ptr());

			std::vector<t_obj_info_vector_ptr>& level_2 = *level_1.back();

			level_2.push_back(t_obj_info_vector_ptr());
			infos = level_2.back().get();
		}
		infos->push_back(t_object_info());
		m_count++;
		return infos->back();
	}

	// The cells of one level, in blocks of 4 by 4.
	//
	// The blocks stand in m_blocks row by row. x and y are counted from m_top_left, which lies
	// above the view: its y is k_view_cell_top, or -8. For an m_width of 3:
	//
	//        x   0-3  4-7  8-11
	//      y    +----+----+----+
	//      0-3  | 0  | 1  | 2  |      block y / 4 * m_width + x / 4,
	//           +----+----+----+      and in the block [y % 4][x % 4]
	//      4-7  | 3  | 4  | 5  |
	//           +----+----+----+
	class t_adventure_map_view_cell_grid
	{
	public:
		t_adventure_map_view_cell_grid(t_screen_rect const& rect)
		{
			resize(rect);
		}

		t_adventure_map_view_cell&       get(t_screen_point const& point);
		t_adventure_map_view_cell const& get(t_screen_point const& point) const;
		bool                             is_valid(t_screen_point const& point) const
		{
			t_screen_point offset = point - m_top_left;

			if (offset.x < 0 || offset.y < 0)
				return false;
			offset.x /= k_block_size;
			offset.y /= k_block_size;
			offset.y *= m_width;
			return offset.x >= 0 && offset.y >= 0 && offset.x < m_width && offset.y < m_blocks->size();
		}
		void resize(t_screen_rect const& rect);

	private:
		enum
		{
			k_block_size = 4
		};

		typedef t_static_vector<t_static_vector<t_adventure_map_view_cell, k_block_size>, k_block_size> t_block;

		t_screen_point                                                   m_top_left;
		i32                                                              m_width; // in blocks
		t_copy_on_write_ptr<std::vector<t_copy_on_write_ptr<t_block> > > m_blocks;
	};

	void t_adventure_map_view_cell_grid::resize(t_screen_rect const& rect)
	{
		assert(is_normalized(rect));
		m_top_left = rect.top_left();
		m_width = (rect.width() + k_block_size - 1) / k_block_size;

		i32 height = (rect.height() + k_block_size - 1) / k_block_size;

		m_blocks->resize(m_width * height);
	}

	t_adventure_map_view_cell& t_adventure_map_view_cell_grid::get(t_screen_point const& point)
	{
		t_screen_point offset = point - m_top_left;
		t_screen_point cell;

		cell.x = offset.x % k_block_size;
		cell.y = offset.y % k_block_size;
		offset.x /= k_block_size;
		offset.y /= k_block_size;
		offset.y *= m_width;
		assert(offset.x >= 0);
		assert(offset.y >= 0);
		assert(offset.x < m_width);
		assert(offset.y < m_blocks->size());
		assert(cell.x >= 0);
		assert(cell.y >= 0);

		t_block& block = *(*m_blocks)[offset.y + offset.x];

		return block[cell.y][cell.x];
	}

	t_adventure_map_view_cell const& t_adventure_map_view_cell_grid::get(t_screen_point const& point) const
	{
		t_screen_point offset = point - m_top_left;

		assert(offset.x < m_width * k_block_size);
		assert(offset.y < m_blocks->size() / m_width * k_block_size);

		t_block const& block = *(*m_blocks)[offset.y / k_block_size * m_width + offset.x / k_block_size];

		return block[offset.y % k_block_size][offset.x % k_block_size];
	}

	i32 compute_vertex_light_helper(i32 left_height, i32 height, i32 right_height)
	{
		return (compute_edge_light(left_height, height) + compute_edge_light(height, right_height)) / 2;
	}

	inline t_screen_rect to_view_cell_coordinates(t_screen_rect const& rect)
	{
		return t_screen_rect(rect.left >> k_view_cell_shift, rect.top >> k_view_cell_shift,
                       (rect.right + k_view_cell_size - 1) >> k_view_cell_shift,
                       (rect.bottom + k_view_cell_size - 1) >> k_view_cell_shift);
	}

	struct t_test_visible
	{
		bool operator()(t_tile_visibility visibility) const
		{
			return visibility == k_tile_visible;
		}
	};

	struct t_test_explored
	{
		bool operator()(t_tile_visibility visibility) const
		{
			return visibility != k_tile_unexplored;
		}
	};

	template <class t_test>
	inline bool is_under_fog_of_war_helper(t_abstract_adventure_map const& adventure_map, i32 team_num,
                                        t_level_map_point_2d const& point, t_map_point_2d const& size, t_test test)
	{
		assert(team_num >= 0);

		i32 first_row = 0;

		if (point.row > first_row)
			first_row = point.row;

		i32 last_row = adventure_map.get_size();

		if (point.row + size.row < last_row)
			last_row = point.row + size.row;

		t_map_point_2d cell;

		for (cell.row = first_row; cell.row < last_row; cell.row++)
		{
			i32 first_column = adventure_map.get_row_start(cell.row);

			if (point.column > first_column)
				first_column = point.column;

			i32 last_column = adventure_map.get_row_end(cell.row);

			if (point.column + size.column < last_column)
				last_column = point.column + size.column;
			for (cell.column = first_column; cell.column < last_column; cell.column++)
			{
				t_abstract_adventure_tile const& tile = adventure_map.get_tile(t_level_map_point_2d(cell, point.level));

				if (test(tile.get_visibility(team_num)))
					return false;
			}
		}
		return true;
	}
}

void t_abstract_adventure_tile::add_intersecting_object_id(i32 object_id)
{
	std::vector<i32>&          ids = *m_intersecting_object_ids;
	std::vector<i32>::iterator position = std::lower_bound(ids.begin(), ids.end(), object_id);

	assert(position == ids.end() || *position != object_id);
	ids.insert(position, object_id);
}

void t_abstract_adventure_tile::remove_intersecting_object_id(i32 object_id)
{
	std::vector<i32>&          ids = *m_intersecting_object_ids;
	std::vector<i32>::iterator position = std::lower_bound(ids.begin(), ids.end(), object_id);

	assert(position != ids.end() && *position == object_id);
	ids.erase(position);
}

i32 const* t_adventure_map_view_cell::shadow_insert(i32 object_id)
{
	std::vector<i32> const&          shadows = *m_shadows.get_const();
	std::vector<i32>::const_iterator position = std::lower_bound(shadows.begin(), shadows.end(), object_id);

	if (position == shadows.end() || *position != object_id)
	{
		i32               index = position - shadows.begin();
		std::vector<i32>& new_shadows = *m_shadows;

		new_shadows.insert(new_shadows.begin() + index, object_id);
		return new_shadows.data() + index;
	}
	return shadows.data() + (position - shadows.begin());
}

// Which sides and corners of the tile the other terrain reaches into.
inline i32 get_transition_code(t_terrain_transition const& transition)
{
	return g_transition_masks[transition.get_mask_set()][transition.get_id()].get_code();
}

// The sides of a tile of water that the land next to it reaches into, together.
static i32 sum_land_transitions(t_abstract_adventure_tile const& tile)
{
	std::vector<t_terrain_transition> const& transitions = tile.get_terrain_transition_vector();
	i32                                      sides = 0;
	i32                                      i = transitions.size();

	while (i--)
	{
		t_terrain_type terrain = transitions[i].get_terrain();

		if (terrain == k_terrain_water || terrain == k_terrain_river)
			continue;

		i32 transition_code = get_transition_code(transitions[i]);
		i32 code = translate_transition_code(transition_code);

		if (code > 255) // a corner
			continue;
		sides |= code;
	}
	return sides;
}

// A tile of water is land too if the land next to it reaches far enough into it.
bool t_abstract_adventure_tile::is_land() const
{
	t_terrain_type terrain = get_terrain();

	if (terrain != k_terrain_water && terrain != k_terrain_river)
		return true;
	return is_land_transition_code(sum_land_transitions(*this));
}

// Never called.
bool t_abstract_adventure_tile::is_river() const
{
	t_terrain_type terrain = get_terrain();

	if (terrain != k_terrain_water && terrain != k_terrain_river)
		return false;
	return is_river_transition_code(sum_land_transitions(*this));
}

void t_adventure_map_view_cell::shadow_erase(i32 object_id)
{
	std::vector<i32> const&          shadows = *m_shadows.get_const();
	std::vector<i32>::const_iterator position = std::lower_bound(shadows.begin(), shadows.end(), object_id);

	if (position != shadows.end() && *position == object_id)
	{
		i32               index = position - shadows.begin();
		std::vector<i32>& new_shadows = *m_shadows;

		new_shadows.erase(new_shadows.begin() + index);
	}
}

class t_abstract_adventure_map::t_impl
{
public:
	struct t_properties
	{
		// The columns that a row has.
		struct t_row_info
		{
			i32 start;
			i32 end;
		};

		i32                     m_size;
		i32                     m_num_levels;
		t_screen_point          m_view_size;
		std::vector<t_row_info> m_rows;
		std::vector<t_row_info> m_vertex_rows;
		i32                    m_terrain_random_seed;
		std::string             m_map_name;
		std::string             m_map_description;
		t_difficulty            m_map_difficulty;
	};

	t_adventure_map_view_cell_grid& get_view_cell_grid(i32 level)
	{
		return (*m_view_cell_grids)[level];
	}
	t_adventure_map_view_cell_grid const& get_view_cell_grid(i32 level) const
	{
		return (*m_view_cell_grids)[level];
	}

	u32                                                          m_next_placement_num;
	t_copy_on_write_ptr<t_properties>                                 m_properties;
	t_copy_on_write_ptr<std::vector<t_adventure_map_view_cell_grid> > m_view_cell_grids; // for each level
	// The number of an object has the three steps to its info:
	//
	//      31                  12 11        6 5         0
	//     +----------------------+-----------+-----------+
	//     |   block of blocks    |   block   |   place   |
	//     +----------------------+-----------+-----------+
	//
	// So 4500 is place 20 in block 6 of the second block of blocks.
	t_object_info_array                                               m_object_infos;
};

t_abstract_adventure_map::t_abstract_adventure_map()
{
}

// Never called.
t_abstract_adventure_map::t_abstract_adventure_map(t_abstract_adventure_map const& other)
	: m_impl(other.m_impl)
{
}

// Never called.
t_abstract_adventure_map::t_abstract_adventure_map(t_params const& params)
{
	init(params);
}

// Never called.
t_abstract_adventure_map::t_abstract_adventure_map(i32 size, i32 num_levels, i32 terrain_random_seed)
{
	t_params params;

	params.size = size;
	params.num_levels = num_levels;
	params.terrain_random_seed = terrain_random_seed;
	init(params);
}

void t_abstract_adventure_map::init(t_params const& params)
{
	t_impl&               impl = *m_impl;
	t_impl::t_properties& properties = *impl.m_properties;

	properties.m_size = params.size;
	properties.m_num_levels = params.num_levels;
	properties.m_view_size.x = properties.m_size * k_adventure_tile_width / 2;
	properties.m_view_size.y = properties.m_size * k_adventure_tile_height / 2;
	properties.m_terrain_random_seed = params.terrain_random_seed;
	properties.m_map_name = k_default_map_name;
	properties.m_map_difficulty = k_difficulty_intermediate;
	impl.m_next_placement_num = 0;

	{
		t_isometric_map<u8> tile_map(properties.m_size, 1, k_adventure_tile_height, 0);
		i32                            row;

		properties.m_rows.resize(properties.m_size);
		for (row = 0; row < properties.m_size; row++)
		{
			properties.m_rows[row].start = tile_map.get_row_start(row);
			properties.m_rows[row].end = tile_map.get_row_end(row);
		}
	}
	{
		t_isometric_vertex_map<u8> tile_vertex_map(properties.m_size, 1, k_adventure_tile_height, 0);
		i32                                   row;

		properties.m_vertex_rows.resize(properties.m_size + 1);
		for (row = 0; row <= properties.m_size; row++)
		{
			properties.m_vertex_rows[row].start = tile_vertex_map.get_row_start(row);
			properties.m_vertex_rows[row].end = tile_vertex_map.get_row_end(row);
		}
	}

	t_screen_point view_size = get_view_size();
	t_screen_rect  view_cell_rect(0, k_view_cell_top, (view_size.x + k_view_cell_size - 1) / k_view_cell_size,
                               (view_size.y + k_view_cell_size - 1) / k_view_cell_size);

	impl.m_view_cell_grids->resize(get_num_levels(), t_adventure_map_view_cell_grid(view_cell_rect));
}

t_abstract_adventure_map::~t_abstract_adventure_map()
{
}

// Never called.
t_abstract_adventure_map& t_abstract_adventure_map::operator=(t_abstract_adventure_map const& other)
{
	m_impl = other.m_impl;
	return *this;
}

// Puts new heights on some corners of a level.
//
// Never called.
t_abstract_adventure_map::t_apply_height_map_result
t_abstract_adventure_map::apply_height_map(i32 level, std::map<t_map_point_2d, i32> const& heights)
{
	assert(level >= 0 && level < get_num_levels());

	t_apply_height_map_result     result;
	t_vector_set<t_map_point_2d>& points = result.points;
	std::map<i32, i32>&           height_changes = result.height_changes;
	t_vector_set<i32>             object_ids;

	for (std::map<t_map_point_2d, i32>::const_iterator i = heights.begin(); i != heights.end(); ++i)
	{
		t_map_point_2d const& point = i->first;

		assert(is_vertex_valid(i->first));

		i32 height = i->second;

		get_tile_vertex(t_level_map_point_2d(point, level)).set_height(height);
		points.insert(point);
		// The light of a corner comes from the heights to its left and to its right.
		if (point.column > get_vertex_row_start(point.row))
			points.insert(point - t_map_point_2d(0, 1));
		if (point.column < get_vertex_row_end(point.row) - 1)
			points.insert(point + t_map_point_2d(0, 1));

		// The four tiles that meet at the corner.
		static t_map_point_2d const k_vertex_offset[]
			= { t_map_point_2d(-1, -1), t_map_point_2d(-1, 0), t_map_point_2d(0, -1), t_map_point_2d(0, 0) };

		for (i32 j = 0; j < ELEMENTS_OF(k_vertex_offset); j++)
		{
			t_map_point_2d tile_point = point + k_vertex_offset[j];

			if (!is_valid(tile_point))
				continue;

			t_abstract_adventure_tile const& tile = get_tile(t_level_map_point_2d(tile_point, level));
			i32                              count = tile.get_intersecting_object_count();

			for (i32 k = 0; k < count; k++)
				object_ids.insert(tile.get_intersecting_object_id(k));
		}
	}

	t_vector_set<t_map_point_2d>::iterator point_iterator = points.begin();

	while (point_iterator != points.end())
	{
		t_map_point_2d vertex_point = *point_iterator;

		assert(is_vertex_valid(vertex_point));

		t_abstract_adventure_tile_vertex const& vertex = get_const_tile_vertex(t_level_map_point_2d(vertex_point, level));
		i32                                     light = compute_vertex_light(t_level_map_point_2d(vertex_point, level));

		if (light != vertex.get_light())
		{
			get_tile_vertex(t_level_map_point_2d(vertex_point, level)).set_light(light);
			++point_iterator;
		}
		else if (heights.find(vertex_point) == heights.end())
			point_iterator = points.erase(point_iterator); // neither its height nor its light has changed
		else
			++point_iterator;
	}

	t_impl& impl = *m_impl;

	for (t_vector_set<i32>::iterator id = object_ids.begin(); id != object_ids.end(); ++id)
	{
		t_abstract_adv_object const& object = get_const_object(*id);
		t_level_map_point_2d         position = get_object_pos(*id);
		i32                          old_height = get_object_height(*id);
		i32                          height = compute_height(object, position);

		if (height != old_height)
		{
			unstamp_object_image(*id);
			impl.m_object_infos[*id].height = height;
			stamp_object_image(*id);
			height_changes.insert(std::make_pair(*id, height - old_height));
		}
	}
	return result;
}

void t_abstract_adventure_map::apply_height_map(t_isometric_vertex_map<i32> const& heights)
{
	i32 num_levels = get_num_levels();
	i32 size = get_size();

	assert(heights.get_levels() == num_levels);
	assert(heights.get_size() == size + 1);

	t_level_map_point_2d point;

	for (point.level = 0; point.level < num_levels; point.level++)
	{
		for (point.row = 0; point.row < size + 1; point.row++)
		{
			i32 row_end = get_vertex_row_end(point.row);
			i32 row_start = get_vertex_row_start(point.row);

			for (point.column = row_start; point.column < row_end; point.column++)
			{
				assert(heights.is_valid(point));
				get_tile_vertex(point).set_height(heights.get(point));
			}
		}
	}
	for (point.level = 0; point.level < num_levels; point.level++)
	{
		for (point.row = 0; point.row < size + 1; point.row++)
		{
			i32 row_end = get_vertex_row_end(point.row);
			i32 row_start = get_vertex_row_start(point.row);

			for (point.column = row_start; point.column < row_end; point.column++)
				get_tile_vertex(point).set_light(compute_vertex_light(point));
		}
	}

	t_impl& impl = *m_impl;
	i32     object_id;

	for (object_id = get_first_object_id(); object_id != k_no_object; object_id = get_next_object_id(object_id))
	{
		if (is_floating(object_id))
			continue;

		t_abstract_adv_object const& object = get_const_object(object_id);
		t_level_map_point_2d         object_pos = get_object_pos(object_id);
		i32                          old_height = get_object_height(object_id);
		i32                          height = compute_height(object, object_pos);

		if (height != old_height)
		{
			unstamp_object_image(object_id);
			impl.m_object_infos[object_id].height = height;
			stamp_object_image(object_id);
		}
	}
}

i32 t_abstract_adventure_map::get_size() const
{
	return m_impl->m_properties->m_size;
}

i32 t_abstract_adventure_map::get_num_levels() const
{
	return m_impl->m_properties->m_num_levels;
}

i32 t_abstract_adventure_map::get_object_height(i32 object_id) const
{
	t_impl const& impl = *m_impl;

	assert(object_id >= 0 && object_id < impl.m_object_infos.get_count());
	return impl.m_object_infos[object_id].height;
}

i32 t_abstract_adventure_map::get_row_start(i32 row) const
{
	assert(row >= 0 && row < get_size());
	return m_impl->m_properties->m_rows[row].start;
}

i32 t_abstract_adventure_map::get_row_end(i32 row) const
{
	assert(row >= 0 && row < get_size());
	return m_impl->m_properties->m_rows[row].end;
}

i32 t_abstract_adventure_map::get_terrain_random_seed() const
{
	return m_impl->m_properties->m_terrain_random_seed;
}

// A tile hangs between four corners and has the row and the column of its upper one:
//
//                        row, column
//                            /\
//                           /  \
//        row + 1, column   /    \   row, column + 1
//                          \    /
//                           \  /
//                            \/
//                   row + 1, column + 1
t_quad<t_abstract_adventure_tile_vertex const&> t_abstract_adventure_map::get_tile_vertex_quad(t_level_map_point_2d point) const
{
	t_abstract_adventure_tile_vertex const& left
	    = get_tile_vertex(t_level_map_point_2d(point.row + 1, point.column, point.level));
	t_abstract_adventure_tile_vertex const& top = get_tile_vertex(point);
	t_abstract_adventure_tile_vertex const& right
	    = get_tile_vertex(t_level_map_point_2d(point.row, point.column + 1, point.level));
	t_abstract_adventure_tile_vertex const& bottom
	    = get_tile_vertex(t_level_map_point_2d(point.row + 1, point.column + 1, point.level));

	return t_quad<t_abstract_adventure_tile_vertex const&>(left, top, right, bottom);
}

t_quad<t_abstract_adventure_tile_vertex&> t_abstract_adventure_map::get_tile_vertex_quad(t_level_map_point_2d point)
{
	t_abstract_adventure_tile_vertex& left
	    = get_tile_vertex(t_level_map_point_2d(point.row + 1, point.column, point.level));
	t_abstract_adventure_tile_vertex& top = get_tile_vertex(point);
	t_abstract_adventure_tile_vertex& right
	    = get_tile_vertex(t_level_map_point_2d(point.row, point.column + 1, point.level));
	t_abstract_adventure_tile_vertex& bottom
	    = get_tile_vertex(t_level_map_point_2d(point.row + 1, point.column + 1, point.level));

	return t_quad<t_abstract_adventure_tile_vertex&>(left, top, right, bottom);
}

i32 t_abstract_adventure_map::get_vertex_row_start(i32 row) const
{
	assert(row >= 0 && row <= get_size());
	return m_impl->m_properties->m_vertex_rows[row].start;
}

i32 t_abstract_adventure_map::get_vertex_row_end(i32 row) const
{
	assert(row >= 0 && row <= get_size());
	return m_impl->m_properties->m_vertex_rows[row].end;
}

t_screen_point t_abstract_adventure_map::get_view_size() const
{
	return m_impl->m_properties->m_view_size;
}

bool t_abstract_adventure_map::is_valid(t_map_point_2d const& point) const
{
	return point.row >= 0 && point.row < get_size() && point.column >= get_row_start(point.row)
	    && point.column < get_row_end(point.row);
}

bool t_abstract_adventure_map::is_valid(t_level_map_point_2d const& point) const
{
	return point.level >= 0 && point.level < get_num_levels() && is_valid(static_cast<t_map_point_2d const&>(point));
}

bool t_abstract_adventure_map::is_vertex_valid(t_map_point_2d const& point) const
{
	return point.row >= 0 && point.row <= get_size() && point.column >= get_vertex_row_start(point.row)
	    && point.column < get_vertex_row_end(point.row);
}

bool t_abstract_adventure_map::is_vertex_valid(t_level_map_point_2d const& point) const
{
	return point.level >= 0 && point.level < get_num_levels() && is_vertex_valid(static_cast<t_map_point_2d const&>(point));
}

t_map_point_2d t_abstract_adventure_map::get_map_point(t_screen_point point) const
{
	return convert_screen_point_to_map(point, k_adventure_tile_height, get_view_size(), get_size());
}

// Ours, not proven: the cast, which changes nothing.
t_screen_point t_abstract_adventure_map::get_screen_point(t_map_point_2d point) const
{
	return convert_map_point_to_screen(point, k_adventure_tile_height, get_view_size(), static_cast<i32>(get_size()));
}

t_adventure_map_view_cell const& t_abstract_adventure_map::get_view_cell(i32 level, t_screen_point point) const
{
	assert(level >= 0 && level < get_num_levels());
	return m_impl->get_view_cell_grid(level).get(point);
}

bool t_abstract_adventure_map::is_valid_view_cell(i32 level, t_screen_point const& point) const
{
	assert(level >= 0 && level < get_num_levels());
	return m_impl->get_view_cell_grid(level).is_valid(point);
}

void t_abstract_adventure_map::stamp_object(i32 object_id)
{
	t_abstract_adv_object const& object = get_const_object(object_id);
	t_level_map_point_2d         object_pos = get_object_pos(object_id);
	t_map_point_2d               size = object.get_footprint().get_size();
	t_map_point_2d               point;

	for (point.column = object_pos.column; point.column < object_pos.column + size.column; point.column++)
	{
		for (point.row = object_pos.row; point.row < object_pos.row + size.row; point.row++)
		{
			if (!is_valid(point))
				continue;

			t_abstract_adventure_tile& tile = get_tile(t_level_map_point_2d(point, object_pos.level));

			tile.add_intersecting_object_id(object_id);
		}
	}
	stamp_object_image(object_id);
}

void t_abstract_adventure_map::unstamp_object(i32 object_id)
{
	unstamp_object_image(object_id);

	t_abstract_adv_object const& object = get_const_object(object_id);
	t_level_map_point_2d         object_pos = get_object_pos(object_id);
	t_map_point_2d               size = object.get_footprint().get_size();
	t_map_point_2d               point;

	for (point.column = object_pos.column; point.column < object_pos.column + size.column; point.column++)
	{
		for (point.row = object_pos.row; point.row < object_pos.row + size.row; point.row++)
		{
			if (!is_valid(point))
				continue;

			t_abstract_adventure_tile& tile = get_tile(t_level_map_point_2d(point, object_pos.level));

			tile.remove_intersecting_object_id(object_id);
		}
	}
}

void t_abstract_adventure_map::on_floating_object(i32 object_id)
{
	on_removing_object(object_id);
}

// Never called.
void t_abstract_adventure_map::on_moving_object(i32 object_id)
{
	if (!is_floating(object_id))
		on_removing_object(object_id);
}

// Never called.
void t_abstract_adventure_map::on_object_moved(i32 object_id)
{
	if (!is_floating(object_id))
		on_object_placed(object_id);
}

void t_abstract_adventure_map::on_object_placed(i32 object_id)
{
	assert(object_id >= 0 && object_id <= m_impl->m_object_infos.get_count());

	t_abstract_adv_object const& object = get_const_object(object_id);
	t_level_map_point_2d         object_pos = get_object_pos(object_id);
	t_impl&                      impl = *m_impl;
	t_object_info*               info;

	if (object_id >= m_impl.get_const()->m_object_infos.get_count())
		info = &impl.m_object_infos.append_new();
	else
		info = &impl.m_object_infos[object_id];
	info->height = compute_height(object, object_pos);
	info->placement_num = impl.m_next_placement_num++;
	stamp_object(object_id);
}

void t_abstract_adventure_map::on_object_sunk(i32 object_id)
{
	on_object_placed(object_id);
}

void t_abstract_adventure_map::on_removing_object(i32 object_id)
{
	unstamp_object(object_id);
}

// Never called.
t_screen_rect t_abstract_adventure_map::compute_object_extent(i32 object_id) const
{
	t_screen_point point = get_screen_point(get_object_pos(object_id));

	point.y -= get_object_height(object_id);

	t_screen_point view_size = get_view_size();

	return intersection(get_object(object_id).get_rect() + point, t_screen_rect(0, -k_max_tile_height, view_size.x, view_size.y));
}

t_screen_rect t_abstract_adventure_map::compute_object_shadow_extent(i32 object_id) const
{
	t_screen_point point = get_screen_point(get_object_pos(object_id));

	point.y -= get_object_height(object_id);

	t_screen_point view_size = get_view_size();

	return intersection(get_object(object_id).get_shadow_rect() + point, t_screen_rect(0, -k_max_tile_height, view_size.x, view_size.y));
}

i32 t_abstract_adventure_map::compute_vertex_light(t_level_map_point_2d const& point) const
{
	assert(is_vertex_valid(point));

	t_abstract_adventure_tile_vertex const& vertex = get_tile_vertex(point);

	if (point.column > get_vertex_row_start(point.row))
	{
		i32 left_height = get_tile_vertex(point + t_map_point_2d(0, -1)).get_height();

		if (point.column < get_vertex_row_end(point.row) - 1)
		{
			i32 right_height = get_tile_vertex(point + t_map_point_2d(0, 1)).get_height();

			return compute_vertex_light_helper(left_height, vertex.get_height(), right_height);
		}
		return compute_edge_light(left_height, vertex.get_height());
	}
	assert(point.column < get_vertex_row_end(point.row) - 1);

	i32 right_height = get_tile_vertex(point + t_map_point_2d(0, 1)).get_height();

	return compute_edge_light(vertex.get_height(), right_height);
}

u32 t_abstract_adventure_map::get_object_placement_num(i32 object_id) const
{
	t_impl const& impl = *m_impl;

	assert(object_id >= 0 && object_id < impl.m_object_infos.get_count());
	return impl.m_object_infos[object_id].placement_num;
}

t_adventure_map_view_cell& t_abstract_adventure_map::get_view_cell(i32 level, t_screen_point point)
{
	assert(level >= 0 && level < get_num_levels());
	return m_impl->get_view_cell_grid(level).get(point);
}

std::string const& t_abstract_adventure_map::get_map_description() const
{
	return m_impl->m_properties->m_map_description;
}

t_difficulty t_abstract_adventure_map::get_map_difficulty() const
{
	return m_impl->m_properties->m_map_difficulty;
}

std::string const& t_abstract_adventure_map::get_map_name() const
{
	return m_impl->m_properties->m_map_name;
}

void t_abstract_adventure_map::set_num_levels(i32 level_count)
{
	if (get_num_levels() == level_count)
		return;
	m_impl->m_properties->m_num_levels = level_count;

	t_screen_point view_size = get_view_size();
	t_screen_rect  view_cell_rect(0, k_view_cell_top, (view_size.x + k_view_cell_size - 1) / k_view_cell_size,
                               (view_size.y + k_view_cell_size - 1) / k_view_cell_size);

	m_impl->m_view_cell_grids->resize(level_count, t_adventure_map_view_cell_grid(view_cell_rect));
}

void t_abstract_adventure_map::set_map_description(std::string const& description)
{
	m_impl->m_properties->m_map_description = description;
}

void t_abstract_adventure_map::set_map_difficulty(t_difficulty difficulty)
{
	m_impl->m_properties->m_map_difficulty = difficulty;
}

void t_abstract_adventure_map::set_map_name(std::string const& name)
{
	m_impl->m_properties->m_map_name = name;
}

// Enters the object into every cell of the view that its shadow or one of its images reaches into.
//
// The images of a cell are kept from the farthest to the nearest, as they are drawn: first what
// lies on the ground, in the order of placing, then what stands, the greater depth first. The depth
// is -(row + column), and the object can add something for each of its images. So an object in row
// 10 and column 12, at -22, is drawn before one in row 11 and column 12, at -23, which covers it.
// At the same depth the object that was placed later is nearer. The images of one object go in from
// the last to the first. So the first is the farthest if they stand, and the nearest if they lie on
// the ground.
void t_abstract_adventure_map::stamp_object_image(i32 object_id)
{
	t_screen_point               view_size = get_view_size();
	t_abstract_adv_object const& object = get_const_object(object_id);
	t_level_map_point_2d         object_pos = get_object_pos(object_id);
	u32                     placement_num = get_object_placement_num(object_id);
	t_screen_point               screen_point = get_screen_point(object_pos);

	screen_point.y -= get_object_height(object_id);

	i32            depth = -(object_pos.row + object_pos.column);
	t_screen_rect  extent = to_view_cell_coordinates(compute_object_shadow_extent(object_id));
	t_screen_point cell;

	for (cell.y = extent.top; cell.y < extent.bottom; cell.y++)
	{
		for (cell.x = extent.left; cell.x < extent.right; cell.x++)
			get_view_cell(object_pos.level, cell).shadow_insert(object_id);
	}

	i32 subimage = object.get_subimage_count();

	while (subimage > 0)
	{
		subimage--;

		i32  subimage_depth = depth + object.get_subimage_depth_offset(subimage);
		bool is_underlay = object.subimage_is_underlay(subimage);

		t_screen_rect subimage_extent
		    = to_view_cell_coordinates(intersection(object.get_subimage_rect(subimage) + screen_point,
                                              t_screen_rect(0, -k_max_tile_height, view_size.x, view_size.y)));

		for (cell.y = subimage_extent.top; cell.y < subimage_extent.bottom; cell.y++)
		{
			for (cell.x = subimage_extent.left; cell.x < subimage_extent.right; cell.x++)
			{
				t_adventure_map_view_cell&                         view_cell = get_view_cell(object_pos.level, cell);
				t_adventure_map_view_cell::t_object_subimage_info* position = view_cell.object_subimage_end();

				if (is_underlay)
				{
					while (position != view_cell.object_subimage_begin())
					{
						i32 other_object_id = position[-1].object_id;
						i32 other_subimage = position[-1].subimage;

						if (get_const_object(other_object_id).subimage_is_underlay(other_subimage))
							break;
						position--;
					}
				}
				else
				{
					while (position != view_cell.object_subimage_begin())
					{
						i32                          other_object_id = position[-1].object_id;
						i32                          other_subimage = position[-1].subimage;
						t_abstract_adv_object const& other = get_const_object(other_object_id);

						if (other.subimage_is_underlay(other_subimage))
							break;

						t_map_point_2d other_object_pos = get_object_pos(other_object_id);
						i32            other_depth
						    = -(other_object_pos.row + other_object_pos.column) + other.get_subimage_depth_offset(other_subimage);

						if (subimage_depth < other_depth
          || (subimage_depth == other_depth && placement_num > get_object_placement_num(other_object_id)))
							break;
						position--;
					}
				}
				view_cell.object_subimage_insert(position,
                                     t_adventure_map_view_cell::t_object_subimage_info(object_id, subimage));
			}
		}
	}
}

void t_abstract_adventure_map::unstamp_object_image(i32 object_id)
{
	t_screen_point               view_size = get_view_size();
	t_abstract_adv_object const& object = get_const_object(object_id);
	t_level_map_point_2d         object_pos = get_object_pos(object_id);
	t_screen_point               screen_point = get_screen_point(object_pos);

	screen_point.y -= get_object_height(object_id);

	i32 subimage = object.get_subimage_count();

	while (subimage > 0)
	{
		subimage--;

		t_screen_rect  extent = to_view_cell_coordinates(
		    intersection(object.get_subimage_rect(subimage) + screen_point,
                   t_screen_rect(0, -k_max_tile_height, view_size.x, view_size.y)));
		t_screen_point cell;

		for (cell.y = extent.top; cell.y < extent.bottom; cell.y++)
		{
			for (cell.x = extent.left; cell.x < extent.right; cell.x++)
			{
				t_adventure_map_view_cell&                         view_cell = get_view_cell(object_pos.level, cell);
				t_adventure_map_view_cell::t_object_subimage_info* position = view_cell.object_subimage_begin();

				for (;;)
				{
					assert(position != view_cell.object_subimage_end());
					if (position->object_id == object_id && position->subimage == subimage)
						break;
					position++;
				}
				view_cell.object_subimage_erase(position);
			}
		}
	}

	t_screen_rect  extent = to_view_cell_coordinates(compute_object_shadow_extent(object_id));
	t_screen_point cell;

	for (cell.y = extent.top; cell.y < extent.bottom; cell.y++)
	{
		for (cell.x = extent.left; cell.x < extent.right; cell.x++)
			get_view_cell(object_pos.level, cell).shadow_erase(object_id);
	}
}

// The mean height of the corners of the cells that the object makes flat, or of all its
// cells if it makes none flat.
i32 t_abstract_adventure_map::compute_height(t_abstract_adv_object const& object, t_level_map_point_2d const& point) const
{
	i32                total = 0;
	i32                count = 0;
	t_footprint const& footprint = object.get_footprint();
	t_map_point_2d     size = footprint.get_size();

	if (footprint.are_any_cells_flat())
	{
		static std::vector<bool> vertex_is_used;

		vertex_is_used.resize((size.row + 1) * (size.column + 1));
		std::fill(vertex_is_used.begin(), vertex_is_used.end(), false);

		std::vector<bool>::iterator column_vertex = vertex_is_used.begin();
		t_map_point_2d              cell;

		// The corners stand column by column, size.row + 1 in each. A cell has four of them:
		//
		//     0 ---- size.row + 1
		//     |           |
		//     1 ---- size.row + 2
		for (cell.column = 0; cell.column < size.column; cell.column++)
		{
			std::vector<bool>::iterator vertex = column_vertex;

			for (cell.row = 0; cell.row < size.row; cell.row++)
			{
				if (footprint.is_cell_flat(cell))
				{
					vertex[0] = true;
					vertex[1] = true;
					vertex[size.row + 1] = true;
					vertex[size.row + 2] = true;
				}
				vertex++;
			}
			column_vertex += size.row + 1;
		}

		std::vector<bool>::iterator vertex = vertex_is_used.begin();
		t_map_point_2d              vertex_point;

		for (vertex_point.column = point.column; vertex_point.column <= point.column + size.column; vertex_point.column++)
		{
			for (vertex_point.row = point.row; vertex_point.row <= point.row + size.row; vertex_point.row++)
			{
				if (*vertex && is_vertex_valid(vertex_point))
				{
					count++;
					total += get_tile_vertex(t_level_map_point_2d(vertex_point, point.level)).get_height();
				}
				vertex++;
			}
		}
	}
	else
	{
		t_map_point_2d vertex_point;

		for (vertex_point.column = point.column; vertex_point.column <= point.column + size.column; vertex_point.column++)
		{
			for (vertex_point.row = point.row; vertex_point.row <= point.row + size.row; vertex_point.row++)
			{
				if (is_vertex_valid(vertex_point))
				{
					count++;
					total += get_tile_vertex(t_level_map_point_2d(vertex_point, point.level)).get_height();
				}
			}
		}
	}
	if (count == 0)
		return 0;
	return (total + count / 2) / count;
}

bool is_under_fog_of_war(t_abstract_adventure_map const& adventure_map, i32 team, t_level_map_point_2d const& point,
                         t_map_point_2d const& size)
{
	return team >= 0 && is_under_fog_of_war_helper(adventure_map, team, point, size, t_test_visible());
}

bool is_under_fog_of_war(t_abstract_adventure_map const& adventure_map, i32 team, i32 object_id)
{
	if (team < 0)
		return false;

	t_level_map_point_2d point = adventure_map.get_object_pos(object_id);
	t_map_point_2d       size = adventure_map.get_object(object_id).get_footprint().get_size();

	return is_under_fog_of_war_helper(adventure_map, team, point, size, t_test_visible());
}

bool is_under_shroud(t_abstract_adventure_map const& adventure_map, i32 team, t_level_map_point_2d const& point,
                     t_map_point_2d const& size)
{
	return team >= 0 && is_under_fog_of_war_helper(adventure_map, team, point, size, t_test_explored());
}

// Never called.
bool is_under_shroud(t_abstract_adventure_map const& adventure_map, i32 team, i32 object_id)
{
	if (team < 0)
		return false;

	t_level_map_point_2d point = adventure_map.get_object_pos(object_id);
	t_map_point_2d       size = adventure_map.get_object(object_id).get_footprint().get_size();

	return is_under_fog_of_war_helper(adventure_map, team, point, size, t_test_explored());
}
