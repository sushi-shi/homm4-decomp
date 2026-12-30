#include "precompiled.h"

#include "metatile_map.h"

#include <algorithm>

#include "enum_operators.h"
#include "metatile_texture.h"
#include "metatile_texture_cache.h"
#include "random.h"
#include "static_vector.h"
#include "vc6_algorithm.h"

class t_metatile_map::t_impl
{
public:
	t_impl(t_abstract_tile_map const& tile_map, i32 seed);

	t_metatile_info& get_metatile_info(t_level_map_point_2d const& metatile_point)
	{
		return m_metatile_data_vector[compute_metatile_index(metatile_point)].metatile_info;
	}
	t_tile_info& get_tile_info(t_level_map_point_2d const& tile_point)
	{
		t_level_map_point_2d metatile_point(tile_point.row / k_tiles_per_metatile, tile_point.column / k_tiles_per_metatile,
                                      tile_point.level);
		t_metatile_data&     metatile_data = m_metatile_data_vector[compute_metatile_index(metatile_point)];

		return metatile_data.tile_infos[tile_point.column % k_tiles_per_metatile][tile_point.row % k_tiles_per_metatile];
	}

	// The metatiles of a row that lie on the map, and the index that column 0 of the row would
	// have on the first level.
	struct t_row_data
	{
		i32 offset;
		i32 start;
		i32 end;
	};

	struct t_metatile_data
	{
		t_metatile_info                                                                           metatile_info;
		t_static_vector<t_static_vector<t_tile_info, k_tiles_per_metatile>, k_tiles_per_metatile> tile_infos;
	};

	i32  compute_metatile_index(t_level_map_point_2d const& metatile_point) const;
	void randomize_metatile_data(i32 seed);

private:
	i32                          m_num_levels;
	i32                          m_metatiles_per_level;
	std::vector<t_row_data>      m_row_data_vector;
	std::vector<t_metatile_data> m_metatile_data_vector;
};

namespace
{
	// A metatile that covers a tile, or a part of it.
	struct t_intersecting_metatile_info
	{
		t_intersecting_metatile_info(t_map_point_2d const& new_point, i32 new_ordinal, bool new_covers_tile)
			: point(new_point), ordinal(new_ordinal), covers_tile(new_covers_tile)
		{
		}

		t_map_point_2d point;
		i32            ordinal;
		bool           covers_tile;
	};

	// The highest comes first.
	struct t_intersecting_metatile_info_ordinal_compare
	{
		bool operator()(t_intersecting_metatile_info const& left, t_intersecting_metatile_info const& right) const
		{
			return left.ordinal > right.ordinal;
		}
	};
}

inline i32 t_metatile_map::t_impl::compute_metatile_index(t_level_map_point_2d const& metatile_point) const
{
	assert(metatile_point.level >= 0 && metatile_point.level < m_num_levels);
	assert(metatile_point.row >= 0 && metatile_point.row < m_row_data_vector.size());

	t_row_data const& row_data = m_row_data_vector[metatile_point.row];

	assert(metatile_point.column >= row_data.start && metatile_point.column < row_data.end);
	return metatile_point.level * m_metatiles_per_level + row_data.offset + metatile_point.column;
}

t_metatile_map::t_impl::t_impl(t_abstract_tile_map const& tile_map, i32 seed)
	: m_metatiles_per_level(0)
{
	i32 tile_row_count;

	tile_map.get_size(tile_row_count, m_num_levels);

	i32 row_count = (tile_row_count + k_tiles_per_metatile - 1) / k_tiles_per_metatile;

	m_row_data_vector.resize(row_count);
	for (i32 row = 0; row < row_count; row++)
	{
		t_row_data& row_data = m_row_data_vector[row];

		row_data.start = row_count;
		row_data.end = 0;
		for (i32 tile_row = row * k_tiles_per_metatile; tile_row < (row + 1) * k_tiles_per_metatile && tile_row < tile_row_count; tile_row++)
		{
			i32 start;
			i32 stop;

			tile_map.get_row_bounds(tile_row, start, stop);
			assert(start >= 0 && stop >= 0 && stop <= row_count * k_tiles_per_metatile);
			assert(start < stop);

			i32 metatile_start = start / k_tiles_per_metatile;
			i32 metatile_stop = (stop + k_tiles_per_metatile - 1) / k_tiles_per_metatile;

			if (metatile_start < row_data.start)
				row_data.start = metatile_start;
			if (metatile_stop > row_data.end)
				row_data.end = metatile_stop;
		}
		assert(row_data.start < row_data.end);
		row_data.offset = m_metatiles_per_level - row_data.start;
		m_metatiles_per_level += row_data.end - row_data.start;
	}
	m_metatile_data_vector.resize(m_metatiles_per_level * m_num_levels);
	randomize_metatile_data(seed);
}

// Gives every metatile its textures, its shift and its place in the stack, and finds for each tile
// the metatiles that show.
//
// A metatile can only reach into the squares around its own, so for each tile the eight neighbors
// of its square are asked. Those that are higher than the own metatile and reach the tile are
// candidates; what lies below the highest one that covers the tile completely is not needed.
//
// In front of each neighbor stands a test whether it could reach the tile with any shift. With a
// shift of 0 to 2 tiles and an edge of 2 it always can.
//
// What a neighbor covers of a square, by its shift and the row of the tile (- nothing, . partly, #
// completely). Columns go the same way, and a neighbor over a corner needs both:
//
//     square of the neighbor    offset.row    tile.row  0 1 2 3
//     row - 1                   0                       . . - -
//                               1                       # . . -
//                               2                       # # . .
//     row + 1                   0                       . . # #
//                               1                       - . . #
//                               2                       - - . .
void t_metatile_map::t_impl::randomize_metatile_data(i32 seed)
{
	t_random_number_generator random_number_generator(seed);
	std::vector<i32>          ordinals(m_metatiles_per_level * m_num_levels);

	for (i32 i = 0; i < ordinals.size(); i++)
		ordinals[i] = i;
	vc6_random_shuffle(ordinals.begin(), ordinals.end(), random_number_generator);

	std::vector<t_metatile_data>::iterator metatile_data;

	for (metatile_data = m_metatile_data_vector.begin(); metatile_data != m_metatile_data_vector.end(); metatile_data++)
	{
		t_metatile_info& metatile_info = metatile_data->metatile_info;

		for (t_terrain_type terrain = k_terrain_water; terrain < k_terrain_count; enum_incr(terrain))
		{
			i32 subtype_count = get_terrain_subtype_count(terrain);

			for (i32 subtype = 0; subtype < subtype_count; subtype++)
			{
				i32 texture_num = random_number_generator() % get_metatile_texture_count(terrain, subtype);

				metatile_info.set_texture_num(terrain, subtype, texture_num);
			}
		}
		for (t_road_type road_type = k_road_gravel; road_type < k_road_type_count; enum_incr(road_type))
		{
			i32 texture_num = random_number_generator() % get_metatile_texture_count(road_type);

			metatile_info.set_texture_num(road_type, texture_num);
		}

		t_map_point_2d offset(random_number_generator() % 3, random_number_generator() % 3);

		metatile_info.set_offset(offset);
	}

	t_level_map_point_2d metatile_point;

	for (metatile_point.level = 0; metatile_point.level < m_num_levels; metatile_point.level++)
	{
		for (metatile_point.row = 0; metatile_point.row < m_row_data_vector.size(); metatile_point.row++)
		{
			t_row_data const& row_data = m_row_data_vector[metatile_point.row];

			for (metatile_point.column = row_data.start; metatile_point.column < row_data.end; metatile_point.column++)
			{
				i32              index = compute_metatile_index(metatile_point);
				t_metatile_data& metatile_data = m_metatile_data_vector[index];
				i32              ordinal = ordinals[index];
				t_map_point_2d   tile;

				for (tile.column = 0; tile.column < k_tiles_per_metatile; tile.column++)
				{
					for (tile.row = 0; tile.row < k_tiles_per_metatile; tile.row++)
					{
						std::vector<t_intersecting_metatile_info> metatiles;

						metatiles.push_back(t_intersecting_metatile_info(metatile_point, ordinal, true));

						if (tile.row < k_tiles_per_metatile)
						{
							t_level_map_point_2d neighbor_point = metatile_point;

							neighbor_point.row--;
							if (neighbor_point.row >= 0)
							{
								t_row_data const& neighbor_row_data = m_row_data_vector[neighbor_point.row];

								if (neighbor_point.column >= neighbor_row_data.start && neighbor_point.column < neighbor_row_data.end)
								{
									i32              neighbor_index = compute_metatile_index(neighbor_point);
									t_metatile_data& neighbor_data = m_metatile_data_vector[neighbor_index];
									i32              neighbor_ordinal = ordinals[neighbor_index];
									t_map_point_2d   offset = neighbor_data.metatile_info.get_offset();

									if (neighbor_ordinal > ordinal && tile.row < offset.row + 2)
										metatiles.push_back(t_intersecting_metatile_info(neighbor_point, neighbor_ordinal, tile.row < offset.row));
								}
							}
						}

						if (tile.row >= 0)
						{
							t_level_map_point_2d neighbor_point = metatile_point;

							neighbor_point.row++;
							if (neighbor_point.row < m_row_data_vector.size())
							{
								t_row_data const& neighbor_row_data = m_row_data_vector[neighbor_point.row];

								if (neighbor_point.column >= neighbor_row_data.start && neighbor_point.column < neighbor_row_data.end)
								{
									i32              neighbor_index = compute_metatile_index(neighbor_point);
									t_metatile_data& neighbor_data = m_metatile_data_vector[neighbor_index];
									i32              neighbor_ordinal = ordinals[neighbor_index];
									t_map_point_2d   offset = neighbor_data.metatile_info.get_offset();

									if (neighbor_ordinal > ordinal && tile.row >= offset.row)
										metatiles.push_back(t_intersecting_metatile_info(neighbor_point, neighbor_ordinal, tile.row >= offset.row + 2));
								}
							}
						}

						if (tile.column < k_tiles_per_metatile)
						{
							t_level_map_point_2d neighbor_point = metatile_point;

							neighbor_point.column--;
							if (neighbor_point.column >= row_data.start)
							{
								i32              neighbor_index = compute_metatile_index(neighbor_point);
								t_metatile_data& neighbor_data = m_metatile_data_vector[neighbor_index];
								i32              neighbor_ordinal = ordinals[neighbor_index];
								t_map_point_2d   offset = neighbor_data.metatile_info.get_offset();

								if (neighbor_ordinal > ordinal && tile.column < offset.column + 2)
									metatiles.push_back(t_intersecting_metatile_info(neighbor_point, neighbor_ordinal, tile.column < offset.column));
							}
						}

						if (tile.column >= 0)
						{
							t_level_map_point_2d neighbor_point = metatile_point;

							neighbor_point.column++;
							if (neighbor_point.column < row_data.end)
							{
								i32              neighbor_index = compute_metatile_index(neighbor_point);
								t_metatile_data& neighbor_data = m_metatile_data_vector[neighbor_index];
								i32              neighbor_ordinal = ordinals[neighbor_index];
								t_map_point_2d   offset = neighbor_data.metatile_info.get_offset();

								if (neighbor_ordinal > ordinal && tile.column >= offset.column)
									metatiles.push_back(t_intersecting_metatile_info(neighbor_point, neighbor_ordinal, tile.column >= offset.column + 2));
							}
						}

						if (tile.row < k_tiles_per_metatile && tile.column < k_tiles_per_metatile)
						{
							t_level_map_point_2d neighbor_point = metatile_point;

							neighbor_point.row--;
							neighbor_point.column--;
							if (neighbor_point.row >= 0)
							{
								t_row_data const& neighbor_row_data = m_row_data_vector[neighbor_point.row];

								if (neighbor_point.column >= neighbor_row_data.start && neighbor_point.column < neighbor_row_data.end)
								{
									i32              neighbor_index = compute_metatile_index(neighbor_point);
									t_metatile_data& neighbor_data = m_metatile_data_vector[neighbor_index];
									i32              neighbor_ordinal = ordinals[neighbor_index];
									t_map_point_2d   offset = neighbor_data.metatile_info.get_offset();

									if (neighbor_ordinal > ordinal && tile.row < offset.row + 2 && tile.column < offset.column + 2)
										metatiles.push_back(t_intersecting_metatile_info(neighbor_point, neighbor_ordinal, tile.row < offset.row && tile.column < offset.column));
								}
							}
						}

						if (tile.row < k_tiles_per_metatile && tile.column >= 0)
						{
							t_level_map_point_2d neighbor_point = metatile_point;

							neighbor_point.row--;
							neighbor_point.column++;
							if (neighbor_point.row >= 0)
							{
								t_row_data const& neighbor_row_data = m_row_data_vector[neighbor_point.row];

								if (neighbor_point.column >= neighbor_row_data.start && neighbor_point.column < neighbor_row_data.end)
								{
									i32              neighbor_index = compute_metatile_index(neighbor_point);
									t_metatile_data& neighbor_data = m_metatile_data_vector[neighbor_index];
									i32              neighbor_ordinal = ordinals[neighbor_index];
									t_map_point_2d   offset = neighbor_data.metatile_info.get_offset();

									if (neighbor_ordinal > ordinal && tile.row < offset.row + 2 && tile.column >= offset.column)
										metatiles.push_back(t_intersecting_metatile_info(neighbor_point, neighbor_ordinal, tile.row < offset.row && tile.column >= offset.column + 2));
								}
							}
						}

						if (tile.row >= 0 && tile.column < k_tiles_per_metatile)
						{
							t_level_map_point_2d neighbor_point = metatile_point;

							neighbor_point.row++;
							neighbor_point.column--;
							if (neighbor_point.row < m_row_data_vector.size())
							{
								t_row_data const& neighbor_row_data = m_row_data_vector[neighbor_point.row];

								if (neighbor_point.column >= neighbor_row_data.start && neighbor_point.column < neighbor_row_data.end)
								{
									i32              neighbor_index = compute_metatile_index(neighbor_point);
									t_metatile_data& neighbor_data = m_metatile_data_vector[neighbor_index];
									i32              neighbor_ordinal = ordinals[neighbor_index];
									t_map_point_2d   offset = neighbor_data.metatile_info.get_offset();

									if (neighbor_ordinal > ordinal && tile.row >= offset.row && tile.column < offset.column + 2)
										metatiles.push_back(t_intersecting_metatile_info(neighbor_point, neighbor_ordinal, tile.row >= offset.row + 2 && tile.column < offset.column));
								}
							}
						}

						if (tile.row >= 0 && tile.column >= 0)
						{
							t_level_map_point_2d neighbor_point = metatile_point;

							neighbor_point.row++;
							neighbor_point.column++;
							if (neighbor_point.row < m_row_data_vector.size())
							{
								t_row_data const& neighbor_row_data = m_row_data_vector[neighbor_point.row];

								if (neighbor_point.column >= neighbor_row_data.start && neighbor_point.column < neighbor_row_data.end)
								{
									i32              neighbor_index = compute_metatile_index(neighbor_point);
									t_metatile_data& neighbor_data = m_metatile_data_vector[neighbor_index];
									i32              neighbor_ordinal = ordinals[neighbor_index];
									t_map_point_2d   offset = neighbor_data.metatile_info.get_offset();

									if (neighbor_ordinal > ordinal && tile.row >= offset.row && tile.column >= offset.column)
										metatiles.push_back(t_intersecting_metatile_info(neighbor_point, neighbor_ordinal, tile.row >= offset.row + 2 && tile.column >= offset.column + 2));
								}
							}
						}

						std::sort(metatiles.begin(), metatiles.end(), t_intersecting_metatile_info_ordinal_compare());

						std::vector<t_intersecting_metatile_info>::iterator last_metatile;

						for (last_metatile = metatiles.begin(); true; last_metatile++)
						{
							assert(last_metatile != metatiles.end());
							if (last_metatile->covers_tile)
								break;
						}
						last_metatile++;

						std::vector<t_map_point_2d> metatile_points;

						metatile_points.reserve(last_metatile - metatiles.begin());
						while (last_metatile != metatiles.begin())
						{
							last_metatile--;
							metatile_points.push_back(last_metatile->point);
						}

						t_tile_info& tile_info = metatile_data.tile_infos[tile.column][tile.row];

						tile_info.set_intersecting_metatile_points(metatile_points);
					}
				}
			}
		}
	}
}

t_metatile_map::t_metatile_map(t_abstract_tile_map const& tile_map, i32 seed)
	: m_impl(new t_impl(tile_map, seed))
{
}

t_metatile_map::t_metatile_map(t_metatile_map const& other)
	: m_impl(new t_impl(*other.m_impl))
{
}

t_metatile_map::~t_metatile_map()
{
}

t_metatile_map::t_metatile_info const& t_metatile_map::get_metatile_info(t_level_map_point_2d const& metatile_point) const
{
	return m_impl->get_metatile_info(metatile_point);
}

t_metatile_map::t_tile_info const& t_metatile_map::get_tile_info(t_level_map_point_2d const& tile_point) const
{
	return m_impl->get_tile_info(tile_point);
}

t_metatile_map& t_metatile_map::operator=(t_metatile_map const& other)
{
	m_impl.reset(new t_impl(*other.m_impl));
	return *this;
}

t_metatile_map::t_tile_info::t_tile_info(t_tile_info const& other)
	: m_metatile_point_count(other.m_metatile_point_count)
{
	if (m_metatile_point_count > 0)
	{
		assert(other.m_metatile_points.get() != NULL);
		m_metatile_points.reset(new t_point[m_metatile_point_count]);
		std::copy(other.m_metatile_points.get(), other.m_metatile_points.get() + m_metatile_point_count,
            m_metatile_points.get());
	}
}

void t_metatile_map::t_tile_info::set_intersecting_metatile_points(std::vector<t_map_point_2d> const& points)
{
	t_owned_array<t_point> metatile_points;

	if (!points.empty())
	{
		metatile_points.reset(new t_point[points.size()]);

		t_point*                                    dest = metatile_points.get();
		std::vector<t_map_point_2d>::const_iterator stop = points.end();
		std::vector<t_map_point_2d>::const_iterator point = points.begin();

		for (; point != stop; point++)
		{
			dest->row = point->row;
			dest->column = point->column;
			dest++;
		}
	}
	m_metatile_points.swap(metatile_points);
	m_metatile_point_count = points.size();
}
