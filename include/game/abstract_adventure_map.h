// The part of the adventure map that only knows tiles and the places and images of objects.
//
// Evidence: the debug map has the names. The order of the virtual functions is that of the tables
// 0x009705dc and 0x00979aec.
#ifndef ABSTRACT_ADVENTURE_MAP_H
#define ABSTRACT_ADVENTURE_MAP_H

#include <assert.h>
#include <iterator>
#include <map>
#include <string>
#include <vector>

#include "abstract_tile.h"
#include "adv_map_point.h"
#include "copy_on_write_ptr.h"
#include "difficulty.h"
#include "map_point_2d.h"
#include "player_color.h"
#include "quad.h"
#include "screen_point.h"
#include "screen_rect.h"
#include "tile_size.h"
#include "vector_set.h"

// Behind the others, as the numbers of the initializers in the debug map say. The order of the
// templates there puts the isometric map in front of the view cells.
#include "isometric_map.h"

class t_abstract_adv_object;
class t_shroud_transition_map;

// The objects are found by the part of the view that they are drawn in: the view is divided into
// square cells, and each cell has a list of the images in it, from the farthest to the nearest.
int const k_view_cell_shift = 5; // the size as a power of 2
int const k_view_cell_size = 1 << k_view_cell_shift; // in pixels

// An object has the number that its map gives it. This one stands for no object, also behind the
// last one of a map.
//
// Evidence: the name is ours.
int const k_no_object = -1;

// Two views that are no team's, for what is drawn. With the first nothing is hidden: the campaign
// editor has it, and the game while a cheat takes the darkness away. With the second nothing is
// drawn but the darkness: the frame of the game sets it while the screen belongs to no player. The
// names are ours.
int const k_team_view_everything = -1;
int const k_team_view_nothing = k_max_players;

class t_abstract_adventure_tile_vertex : public t_abstract_tile_vertex
{
};

// A tile with the objects that cover it.
//
// Evidence: the assertion of get_intersecting_object_id has the path of this
// file in the debug build.
class t_abstract_adventure_tile : public t_abstract_tile
{
public:
	bool is_land() const;
	// Evidence: the name is ours. In the debug build only the map had the function; its callers in
	// the game have one more copied call.
	bool is_ocean() const
	{
		return !is_land();
	}
	bool is_river() const;
	int  get_intersecting_object_count() const
	{
		return m_intersecting_object_ids->size();
	}
	int get_intersecting_object_id(int arg) const
	{
		assert(arg >= 0 && arg < get_intersecting_object_count());
		return (*m_intersecting_object_ids)[arg];
	}

private:
	friend class t_abstract_adventure_map;

	void add_intersecting_object_id(int object_id);
	void remove_intersecting_object_id(int object_id);

	t_copy_on_write_ptr<std::vector<int> > m_intersecting_object_ids; // sorted
}; // SIZE(t_abstract_adventure_tile, 0xc)

// A cell of the view of the map, 32 pixels wide and high, with the images that reach into it.
//
// Evidence: the debug map has the names of the functions and of both classes. Behind the tile, as
// there and in Complete: the functions of a vector of int stand in front of those of a vector of
// t_object_subimage_info. With this class in front of the tile get() 0x00408f70 and split()
// 0x004099a0 trade their places. Its two ordinary functions stand in abstract_adventure_map.cpp;
// no build names a file of its own.
class t_adventure_map_view_cell
{
public:
	// One of the parts that an object is drawn in.
	struct t_object_subimage_info
	{
		t_object_subimage_info(int new_object_id, int new_subimage)
			: object_id(new_object_id), subimage(new_subimage)
		{
		}

		int object_id;
		int subimage;
	};
	typedef std::vector<t_object_subimage_info>::const_reverse_iterator t_const_reverse_iterator;

	virtual ~t_adventure_map_view_cell()
	{
	}

	// From the farthest to the nearest.
	t_object_subimage_info const* object_subimage_begin() const
	{
		return m_object_subimages->begin();
	}
	t_object_subimage_info const* object_subimage_end() const
	{
		return m_object_subimages->end();
	}
	// Evidence: nothing calls it. In the debug build the vector's size() comes a round earlier than
	// insert() alone asks for it; an inline function here that asks empty() gives that place. The
	// name is ours, after its neighbours.
	bool object_subimage_empty() const
	{
		return m_object_subimages->empty();
	}
	t_const_reverse_iterator object_subimage_rbegin() const
	{
		return m_object_subimages->rbegin();
	}
	t_const_reverse_iterator object_subimage_rend() const
	{
		return m_object_subimages->rend();
	}
	t_object_subimage_info* object_subimage_begin()
	{
		return m_object_subimages->begin();
	}
	t_object_subimage_info* object_subimage_end()
	{
		return m_object_subimages->end();
	}
	t_object_subimage_info* object_subimage_erase(t_object_subimage_info* position)
	{
		return m_object_subimages->erase(position);
	}
	t_object_subimage_info* object_subimage_insert(t_object_subimage_info* position, t_object_subimage_info info)
	{
		return m_object_subimages->insert(position, info);
	}

	// The numbers of the objects whose shadows reach into the cell.
	int const* shadow_begin() const
	{
		return m_shadows->begin();
	}
	int const* shadow_end() const
	{
		return m_shadows->end();
	}
	void       shadow_erase(int object_id);
	int const* shadow_insert(int object_id); // each object is there once

private:
	t_copy_on_write_ptr<std::vector<t_object_subimage_info> > m_object_subimages;
	t_copy_on_write_ptr<std::vector<int> >                    m_shadows;
};

class t_abstract_adventure_map
{
public:
	struct t_params
	{
		int  size;
		int  num_levels;
		long terrain_random_seed;
	};

	// What a new ground changes.
	//
	// Evidence: the debug map and the campaign editor have the members of the two containers where
	// a definition in this header puts them, also in map_renderer, which does not use it.
	struct t_apply_height_map_result
	{
		t_vector_set<t_map_point_2d> points;         // the corners that have another height or another light now
		std::map<int, int>           height_changes; // of the objects, by their number

		void swap(t_apply_height_map_result& other)
		{
			points.swap(other.points);
			height_changes.swap(other.height_changes);
		}
	};

	t_abstract_adventure_map(t_params const& params);
	t_abstract_adventure_map(int size, int num_levels, long terrain_random_seed);
	t_abstract_adventure_map(t_abstract_adventure_map const& other);

	virtual ~t_abstract_adventure_map();

	virtual int compute_height(t_abstract_adv_object const& object, t_level_map_point_2d const& point) const;
	// The objects have numbers. k_no_object stands for none.
	virtual int                                             get_first_object_id() const = 0;
	virtual int                                             get_last_object_id() const = 0;
	virtual int                                             get_next_object_id(int object_id) const = 0;
	virtual t_abstract_adv_object&                          get_object(int object_id) = 0;
	virtual t_abstract_adv_object const&                    get_object(int object_id) const = 0;
	virtual t_level_map_point_2d                            get_object_pos(int object_id) const = 0;
	virtual int                                             get_prev_object_id(int object_id) const = 0;
	virtual t_shroud_transition_map*                        get_shroud_transition_map_ptr(int team) = 0;
	virtual t_shroud_transition_map const*                  get_shroud_transition_map_ptr(int team) const = 0;
	virtual t_abstract_adventure_tile const&                get_tile(t_level_map_point_2d point) const = 0;
	virtual t_abstract_adventure_tile&                      get_tile(t_level_map_point_2d point) = 0;
	virtual t_abstract_adventure_tile_vertex const&         get_tile_vertex(t_level_map_point_2d point) const = 0;
	virtual t_abstract_adventure_tile_vertex&               get_tile_vertex(t_level_map_point_2d point) = 0;
	virtual t_quad<t_abstract_adventure_tile_vertex const&> get_tile_vertex_quad(t_level_map_point_2d point) const;
	virtual t_quad<t_abstract_adventure_tile_vertex&>       get_tile_vertex_quad(t_level_map_point_2d point);
	virtual bool                                            is_floating(int object_id) const = 0;

	t_abstract_adv_object const& get_const_object(int object_id) const
	{
		return get_object(object_id);
	}
	t_shroud_transition_map const* get_const_shroud_transition_map_ptr(int team) const
	{
		return get_shroud_transition_map_ptr(team);
	}
	t_abstract_adventure_tile const& get_const_tile(t_level_map_point_2d point) const
	{
		return get_tile(point);
	}
	t_abstract_adventure_tile_vertex const& get_const_tile_vertex(t_level_map_point_2d point) const
	{
		return get_tile_vertex(point);
	}
	// Evidence: nothing calls it. The debug map has the other four of these functions. In
	// abstract_adventure_map it has the constructor of this quad in front of that of the other one,
	// where only an inline function read before apply_height_map() can ask for it.
	t_quad<t_abstract_adventure_tile_vertex const&> get_const_tile_vertex_quad(t_level_map_point_2d point) const
	{
		return get_tile_vertex_quad(point);
	}
	t_apply_height_map_result        apply_height_map(int level, std::map<t_map_point_2d, int> const& heights);
	void                             apply_height_map(t_isometric_vertex_map<int> const& heights);
	t_map_point_2d                   get_map_point(t_screen_point point) const;
	std::string const&               get_map_description() const;
	t_difficulty                     get_map_difficulty() const;
	std::string const&               get_map_name() const;
	int                              get_num_levels() const;
	int                              get_object_height(int object_id) const;
	int                              get_row_end(int row) const;
	int                              get_row_start(int row) const;
	t_screen_point                   get_screen_point(t_map_point_2d point) const;
	int                              get_size() const;
	long                             get_terrain_random_seed() const;
	int                              get_vertex_row_end(int row) const;
	int                              get_vertex_row_start(int row) const;
	t_adventure_map_view_cell const& get_view_cell(int level, t_screen_point point) const;
	t_screen_point                   get_view_size() const;
	bool                             is_valid(t_map_point_2d const& point) const;
	bool                             is_valid(t_level_map_point_2d const& point) const;
	bool                             is_valid_view_cell(int level, t_screen_point const& point) const;
	bool                             is_vertex_valid(t_map_point_2d const& point) const;
	bool                             is_vertex_valid(t_level_map_point_2d const& point) const;

	t_abstract_adventure_map& operator=(t_abstract_adventure_map const& other);

protected:
	t_abstract_adventure_map();

	friend class t_adventure_object;

	void         init(t_params const& params);
	void         on_floating_object(int object_id); // it is taken off the tiles while it is moved or changed
	void         on_moving_object(int object_id);
	void         on_object_moved(int object_id);
	void         on_object_placed(int object_id);
	void         on_object_sunk(int object_id); // it is on the tiles again
	void         on_removing_object(int object_id);
	void         set_map_description(std::string const& description);
	void         set_map_difficulty(t_difficulty difficulty);
	void         set_map_name(std::string const& name);
	virtual void set_num_levels(int level_count);
	virtual void stamp_object(int object_id);
	virtual void unstamp_object(int object_id);

private:
	class t_impl;

	t_screen_rect compute_object_extent(int object_id) const;
	t_screen_rect compute_object_shadow_extent(int object_id) const;
	int           compute_vertex_light(t_level_map_point_2d const& point) const;
	// The later an object was placed the higher is its number. It decides which of two objects at
	// the same depth is drawn first.
	unsigned                   get_object_placement_num(int object_id) const;
	t_adventure_map_view_cell& get_view_cell(int level, t_screen_point point);
	void                       stamp_object_image(int object_id);
	void                       unstamp_object_image(int object_id);

	t_copy_on_write_ptr<t_impl> m_impl;
}; // SIZE(t_abstract_adventure_map, 0x8)

// Where an object is drawn when it stands on the point.
inline t_screen_point get_screen_point(t_abstract_adventure_map const& map, t_abstract_adv_object const& object,
                                       t_level_map_point_2d const& point)
{
	t_screen_point result = map.get_screen_point(point);

	result.y -= map.compute_height(object, point);
	return result;
}

// Fog of war: the team sees none of these tiles now. Shroud: it has never seen one of them.
bool is_under_fog_of_war(t_abstract_adventure_map const& adventure_map, int team, int object_id);
bool is_under_shroud(t_abstract_adventure_map const& adventure_map, int team, int object_id);
bool is_under_fog_of_war(t_abstract_adventure_map const& adventure_map, int team, t_level_map_point_2d const& point,
                         t_map_point_2d const& size);
bool is_under_shroud(t_abstract_adventure_map const& adventure_map, int team, t_level_map_point_2d const& point,
                     t_map_point_2d const& size);

#endif
