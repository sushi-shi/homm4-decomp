// The metatiles that cover a map.
//
// The ground is not painted tile by tile: a metatile is a picture of several tiles that belong
// together. Every square of 4 by 4 tiles has one, which is shifted a little and overlaps its
// neighbors. Which of two metatiles lies on top is random. So a tile shows the highest metatile
// that covers it completely, and over it the parts of the still higher ones.
//
// The picture has 10 by 10 tiles. It covers the 6 in the middle completely (#) and the 2 on
// each side of them partly (.). Where it lies says the offset, 0 to 2 in each direction. 1 is
// the middle of the square:
//
//   tile of the square   -4  -3  -2  -1 | 0   1   2   3 | 4   5   6   7
//   offset 0              .   .   #   # | #   #   #   # | .   .
//   offset 1                  .   .   # | #   #   #   # | #   .   .
//   offset 2                      .   . | #   #   #   # | #   #   .   .
//
// Evidence: the debug build completes t_owned_ptr<t_impl> before the array of points in
// t_tile_info. So that class is not defined in front of m_impl. That both nested classes stand
// behind t_metatile_map is chosen, not proven. The constructor of
// t_metatile_info is that of the compiler: t_metatile_data needs it behind its own destructor.
#ifndef METATILE_MAP_H
#define METATILE_MAP_H

#include <assert.h>
#include <vector>

#include "adv_map_point.h"
#include "owned_array.h"
#include "owned_ptr.h"
#include "terrain.h"

int const k_tiles_per_metatile = 4;

class t_metatile_map
{
public:
	// What the metatiles have to know of a map: its size, and which columns of a row lie on it.
	class t_abstract_tile_map
	{
	public:
		virtual void get_size(int& row_count, int& level_count) const = 0;
		virtual void get_row_bounds(int row, int& start_column, int& stop_column) const = 0;

	protected:
		~t_abstract_tile_map()
		{
		}
	}; // SIZE(t_abstract_tile_map, 0x4)

	class t_metatile_info;
	class t_tile_info;

	t_metatile_map(t_abstract_tile_map const& tile_map, long seed);
	t_metatile_map(t_metatile_map const& other);
	virtual ~t_metatile_map();
	t_metatile_map& operator=(t_metatile_map const& other);

	// The point of a metatile, and that of a tile.
	t_metatile_info const& get_metatile_info(t_level_map_point_2d const& metatile_point) const;
	t_tile_info const&     get_tile_info(t_level_map_point_2d const& tile_point) const;

private:
	class t_impl;

	t_owned_ptr<t_impl> m_impl;
}; // SIZE(t_metatile_map, 0x8)

// Which texture a metatile shows, for each kind of ground that a tile of it can have.
class t_metatile_map::t_metatile_info
{
public:
	int get_texture_num(t_road_type road_type) const
	{
		assert(road_type >= 0 && road_type < k_road_type_count);
		assert(road_type != k_road_none);
		return m_road_texture_nums[road_type - 1];
	}
	void set_texture_num(t_road_type road_type, int texture_num)
	{
		assert(road_type >= 0 && road_type < k_road_type_count);
		assert(road_type != k_road_none);
		m_road_texture_nums[road_type - 1] = texture_num;
	}
	int get_texture_num(t_terrain_type terrain, int terrain_subtype) const
	{
		assert(terrain >= 0 && terrain < k_terrain_count);
		assert(terrain_subtype >= 0 && terrain_subtype < get_terrain_subtype_count(terrain));
		return m_terrain_texture_nums[terrain][terrain_subtype];
	}
	void set_texture_num(t_terrain_type terrain, int terrain_subtype, int texture_num)
	{
		assert(terrain >= 0 && terrain < k_terrain_count);
		assert(terrain_subtype >= 0 && terrain_subtype < get_terrain_subtype_count(terrain));
		m_terrain_texture_nums[terrain][terrain_subtype] = texture_num;
	}
	// How far the metatile is shifted, 0 to 2 tiles. 1 is the middle of its square.
	t_map_point_2d const& get_offset() const
	{
		return m_offset;
	}
	void set_offset(t_map_point_2d const& offset)
	{
		m_offset = offset;
	}

private:
	int            m_road_texture_nums[k_road_type_count - 1];
	int            m_terrain_texture_nums[k_terrain_count][2];
	t_map_point_2d m_offset;
}; // SIZE(t_metatile_info, 0xac)

// The metatiles that show on a tile, from the lowest to the highest.
class t_metatile_map::t_tile_info
{
public:
	t_tile_info()
		: m_metatile_point_count(0)
	{
	}
	t_tile_info(t_tile_info const& other);
	t_tile_info& operator=(t_tile_info const& other)
	{
		t_tile_info temp(other);

		m_metatile_points.swap(temp.m_metatile_points);
		std::swap(m_metatile_point_count, temp.m_metatile_point_count);
		return *this;
	}

	int get_intersecting_metatile_count() const
	{
		return m_metatile_point_count;
	}
	t_map_point_2d get_intersecting_metatile_point(int metatile_num) const
	{
		assert(metatile_num >= 0 && metatile_num < m_metatile_point_count);

		t_point const& point = m_metatile_points[metatile_num];

		return t_map_point_2d(point.row, point.column);
	}
	void set_intersecting_metatile_points(std::vector<t_map_point_2d> const& points);

private:
	struct t_point
	{
		unsigned char row;
		unsigned char column;
	};

	t_owned_array<t_point> m_metatile_points;
	int                    m_metatile_point_count;
};

#endif
