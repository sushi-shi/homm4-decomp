// The part of the adventure map that only knows tiles and the places and images of objects.
#ifndef ABSTRACT_ADVENTURE_MAP_H
#define ABSTRACT_ADVENTURE_MAP_H

#include <assert.h>
#include <iterator>
#include <map>
#include <string>
#include <vector>

#include "fixed_ints.h"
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

// The order of the templates there puts the isometric map in front of the view cells.
#include "isometric_map.h"

class t_abstract_adv_object;
class t_shroud_transition_map;

// The objects are found by the part of the view that they are drawn in: the view is divided into
// square cells, and each cell has a list of the images in it, from the farthest to the nearest.
i32 const k_view_cell_shift = 5; // the size as a power of 2
i32 const k_view_cell_size = 1 << k_view_cell_shift; // in pixels

// An object has the number that its map gives it. This one stands for no object, also behind the
// last one of a map.
i32 const k_no_object = -1;

// Two views that are no team's, for what is drawn. With the first nothing is hidden: the campaign
// editor has it, and the game while a cheat takes the darkness away. With the second nothing is
// drawn but the darkness: the frame of the game sets it while the screen belongs to no player.
i32 const k_team_view_everything = -1;
i32 const k_team_view_nothing = k_max_players;

class t_abstract_adventure_tile_vertex : public t_abstract_tile_vertex
{
};

// A tile with the objects that cover it.
class t_abstract_adventure_tile : public t_abstract_tile
{
public:
	bool is_land() const;
	bool is_ocean() const
	{
		return !is_land();
	}
	bool is_river() const;
	i32  get_intersecting_object_count() const
	{
		return m_intersecting_object_ids->size();
	}
	i32 get_intersecting_object_id(i32 arg) const
	{
		assert(arg >= 0 && arg < get_intersecting_object_count());
		return (*m_intersecting_object_ids)[arg];
	}

private:
	friend class t_abstract_adventure_map;

	void add_intersecting_object_id(i32 object_id);
	void remove_intersecting_object_id(i32 object_id);

	t_copy_on_write_ptr<std::vector<i32> > m_intersecting_object_ids; // sorted
};

// A cell of the view of the map, 32 pixels wide and high, with the images that reach into it.
class t_adventure_map_view_cell
{
public:
	// One of the parts that an object is drawn in.
	struct t_object_subimage_info
	{
		t_object_subimage_info(i32 new_object_id, i32 new_subimage)
			: object_id(new_object_id), subimage(new_subimage)
		{
		}

		i32 object_id;
		i32 subimage;
	};
	typedef std::vector<t_object_subimage_info>::const_reverse_iterator t_const_reverse_iterator;

	virtual ~t_adventure_map_view_cell()
	{
	}

	// From the farthest to the nearest.
	t_object_subimage_info const* object_subimage_begin() const
	{
		return m_object_subimages->data();
	}
	t_object_subimage_info const* object_subimage_end() const
	{
		return m_object_subimages->data() + m_object_subimages->size();
	}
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
		return m_object_subimages->data();
	}
	t_object_subimage_info* object_subimage_end()
	{
		return m_object_subimages->data() + m_object_subimages->size();
	}
	t_object_subimage_info* object_subimage_erase(t_object_subimage_info* position)
	{
		i32 index = position - m_object_subimages->data();

		m_object_subimages->erase(m_object_subimages->begin() + index);
		return m_object_subimages->data() + index;
	}
	t_object_subimage_info* object_subimage_insert(t_object_subimage_info* position, t_object_subimage_info info)
	{
		i32 index = position - m_object_subimages->data();

		m_object_subimages->insert(m_object_subimages->begin() + index, info);
		return m_object_subimages->data() + index;
	}

	// The numbers of the objects whose shadows reach into the cell.
	i32 const* shadow_begin() const
	{
		return m_shadows->data();
	}
	i32 const* shadow_end() const
	{
		return m_shadows->data() + m_shadows->size();
	}
	void       shadow_erase(i32 object_id);
	i32 const* shadow_insert(i32 object_id); // each object is there once

private:
	t_copy_on_write_ptr<std::vector<t_object_subimage_info> > m_object_subimages;
	t_copy_on_write_ptr<std::vector<i32> >                    m_shadows;
};

class t_abstract_adventure_map
{
public:
	struct t_params
	{
		i32  size;
		i32  num_levels;
		i32 terrain_random_seed;
	};

	// What a new ground changes.
	struct t_apply_height_map_result
	{
		t_vector_set<t_map_point_2d> points;         // the corners that have another height or another light now
		std::map<i32, i32>           height_changes; // of the objects, by their number

		void swap(t_apply_height_map_result& other)
		{
			points.swap(other.points);
			height_changes.swap(other.height_changes);
		}
	};

	t_abstract_adventure_map(t_params const& params);
	t_abstract_adventure_map(i32 size, i32 num_levels, i32 terrain_random_seed);
	t_abstract_adventure_map(t_abstract_adventure_map const& other);

	virtual ~t_abstract_adventure_map();

	virtual i32 compute_height(t_abstract_adv_object const& object, t_level_map_point_2d const& point) const;
	// The objects have numbers. k_no_object stands for none.
	virtual i32                                             get_first_object_id() const = 0;
	virtual i32                                             get_last_object_id() const = 0;
	virtual i32                                             get_next_object_id(i32 object_id) const = 0;
	virtual t_abstract_adv_object&                          get_object(i32 object_id) = 0;
	virtual t_abstract_adv_object const&                    get_object(i32 object_id) const = 0;
	virtual t_level_map_point_2d                            get_object_pos(i32 object_id) const = 0;
	virtual i32                                             get_prev_object_id(i32 object_id) const = 0;
	virtual t_shroud_transition_map*                        get_shroud_transition_map_ptr(i32 team) = 0;
	virtual t_shroud_transition_map const*                  get_shroud_transition_map_ptr(i32 team) const = 0;
	virtual t_abstract_adventure_tile const&                get_tile(t_level_map_point_2d point) const = 0;
	virtual t_abstract_adventure_tile&                      get_tile(t_level_map_point_2d point) = 0;
	virtual t_abstract_adventure_tile_vertex const&         get_tile_vertex(t_level_map_point_2d point) const = 0;
	virtual t_abstract_adventure_tile_vertex&               get_tile_vertex(t_level_map_point_2d point) = 0;
	virtual t_quad<t_abstract_adventure_tile_vertex const&> get_tile_vertex_quad(t_level_map_point_2d point) const;
	virtual t_quad<t_abstract_adventure_tile_vertex&>       get_tile_vertex_quad(t_level_map_point_2d point);
	virtual bool                                            is_floating(i32 object_id) const = 0;

	t_abstract_adv_object const& get_const_object(i32 object_id) const
	{
		return get_object(object_id);
	}
	t_shroud_transition_map const* get_const_shroud_transition_map_ptr(i32 team) const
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
	t_quad<t_abstract_adventure_tile_vertex const&> get_const_tile_vertex_quad(t_level_map_point_2d point) const
	{
		return get_tile_vertex_quad(point);
	}
	t_apply_height_map_result        apply_height_map(i32 level, std::map<t_map_point_2d, i32> const& heights);
	void                             apply_height_map(t_isometric_vertex_map<i32> const& heights);
	t_map_point_2d                   get_map_point(t_screen_point point) const;
	std::string const&               get_map_description() const;
	t_difficulty                     get_map_difficulty() const;
	std::string const&               get_map_name() const;
	i32                              get_num_levels() const;
	i32                              get_object_height(i32 object_id) const;
	i32                              get_row_end(i32 row) const;
	i32                              get_row_start(i32 row) const;
	t_screen_point                   get_screen_point(t_map_point_2d point) const;
	i32                              get_size() const;
	i32                             get_terrain_random_seed() const;
	i32                              get_vertex_row_end(i32 row) const;
	i32                              get_vertex_row_start(i32 row) const;
	t_adventure_map_view_cell const& get_view_cell(i32 level, t_screen_point point) const;
	t_screen_point                   get_view_size() const;
	bool                             is_valid(t_map_point_2d const& point) const;
	bool                             is_valid(t_level_map_point_2d const& point) const;
	bool                             is_valid_view_cell(i32 level, t_screen_point const& point) const;
	bool                             is_vertex_valid(t_map_point_2d const& point) const;
	bool                             is_vertex_valid(t_level_map_point_2d const& point) const;

	t_abstract_adventure_map& operator=(t_abstract_adventure_map const& other);

protected:
	t_abstract_adventure_map();

	friend class t_adventure_object;

	void         init(t_params const& params);
	void         on_floating_object(i32 object_id); // it is taken off the tiles while it is moved or changed
	void         on_moving_object(i32 object_id);
	void         on_object_moved(i32 object_id);
	void         on_object_placed(i32 object_id);
	void         on_object_sunk(i32 object_id); // it is on the tiles again
	void         on_removing_object(i32 object_id);
	void         set_map_description(std::string const& description);
	void         set_map_difficulty(t_difficulty difficulty);
	void         set_map_name(std::string const& name);
	virtual void set_num_levels(i32 level_count);
	virtual void stamp_object(i32 object_id);
	virtual void unstamp_object(i32 object_id);

private:
	class t_impl;

	t_screen_rect compute_object_extent(i32 object_id) const;
	t_screen_rect compute_object_shadow_extent(i32 object_id) const;
	i32           compute_vertex_light(t_level_map_point_2d const& point) const;
	// The later an object was placed the higher is its number. It decides which of two objects at
	// the same depth is drawn first.
	u32                   get_object_placement_num(i32 object_id) const;
	t_adventure_map_view_cell& get_view_cell(i32 level, t_screen_point point);
	void                       stamp_object_image(i32 object_id);
	void                       unstamp_object_image(i32 object_id);

	t_copy_on_write_ptr<t_impl> m_impl;
};

// Where an object is drawn when it stands on the point.
inline t_screen_point get_screen_point(t_abstract_adventure_map const& map, t_abstract_adv_object const& object,
                                       t_level_map_point_2d const& point)
{
	t_screen_point result = map.get_screen_point(point);

	result.y -= map.compute_height(object, point);
	return result;
}

// Fog of war: the team sees none of these tiles now. Shroud: it has never seen one of them.
bool is_under_fog_of_war(t_abstract_adventure_map const& adventure_map, i32 team, i32 object_id);
bool is_under_shroud(t_abstract_adventure_map const& adventure_map, i32 team, i32 object_id);
bool is_under_fog_of_war(t_abstract_adventure_map const& adventure_map, i32 team, t_level_map_point_2d const& point,
                         t_map_point_2d const& size);
bool is_under_shroud(t_abstract_adventure_map const& adventure_map, i32 team, t_level_map_point_2d const& point,
                     t_map_point_2d const& size);

#endif
