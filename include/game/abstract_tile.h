// The ground of a tile of the adventure map: its terrain, the transitions to its neighbors and what
// each team can see of it. And the corners of the tiles, which have the heights and the light.
//
// Evidence: the debug map has the names of the functions and classes. The bits of the transitions
// and of the terrain are those that the drawing functions of map_renderer read.
#ifndef ABSTRACT_TILE_H
#define ABSTRACT_TILE_H

#include <assert.h>
#include <limits.h>
#include <streambuf>
#include <vector>

#include "copy_on_write_ptr.h"
#include "terrain.h"
#include "terrain_subtype.h"

enum t_skill_mastery;

enum t_tile_visibility
{
	k_tile_unexplored,
	k_tile_explored,
	k_tile_visible,
	k_tile_visibility_count
};

// A terrain that reaches into the tile from its neighbors, and the mask that says where.
class t_terrain_transition
{
public:
	t_terrain_type get_terrain() const
	{
		return static_cast<t_terrain_type>(m_terrain);
	}
	int get_terrain_subtype() const
	{
		return m_terrain_subtype;
	}
	unsigned get_id() const // of the mask in its set
	{
		return m_id;
	}
	unsigned get_mask_set() const
	{
		return m_mask_set;
	}
	void set_terrain(t_terrain_type terrain)
	{
		assert(terrain >= 0 && terrain < k_terrain_count);
		m_terrain = terrain;
	}
	void set_terrain_subtype(int new_subtype)
	{
		assert(new_subtype >= 0 && new_subtype < k_terrain_subtype_max);
		m_terrain_subtype = new_subtype;
	}
	void set_id(unsigned id)
	{
		m_id = id;
	}
	void set_mask_set(unsigned mask_set)
	{
		m_mask_set = mask_set;
	}

private:
	unsigned m_terrain : 5;
	unsigned m_terrain_subtype : 1;
	unsigned m_id : 9;
	unsigned m_mask_set : 5;
}; // SIZE(t_terrain_transition, 0x4)

class t_road_transition
{
public:
	// Without a road the mask cuts a piece out of the roads below.
	t_road_type get_road_type() const
	{
		return static_cast<t_road_type>(m_road_type);
	}
	unsigned get_id() const
	{
		return m_id;
	}
	unsigned get_mask_set() const
	{
		return m_mask_set;
	}
	void set_road_type(t_road_type new_road_type)
	{
		assert(new_road_type >= 0 && new_road_type < k_road_type_count);
		m_road_type = new_road_type;
	}
	void set_id(unsigned id)
	{
		m_id = id;
	}
	void set_mask_set(unsigned mask_set)
	{
		m_mask_set = mask_set;
	}

private:
	unsigned short m_road_type : 2;
	unsigned short m_id : 9;
	unsigned short m_mask_set : 5;
}; // SIZE(t_road_transition, 0x2)

class t_abstract_tile
{
public:
	t_abstract_tile()
		: m_terrain(k_terrain_water), m_terrain_subtype(k_water_shallow), m_road_type(k_road_none), m_rock_terrain_type(k_rock_none),
		  m_has_rock_terrain_transition(false), m_visibility_data(compute_default_visibility_data())
	{
	}

	t_skill_mastery get_anti_stealth(int team_num) const;
	t_road_type     get_road_type() const
	{
		return static_cast<t_road_type>(m_road_type);
	}
	t_road_transition const& get_road_transition(int transition_num) const
	{
		assert(transition_num >= 0 && transition_num < m_transition_info_ptr->road_vector.size());
		return m_transition_info_ptr->road_vector[transition_num];
	}
	std::vector<t_road_transition> const& get_road_transition_vector() const
	{
		return m_transition_info_ptr->road_vector;
	}
	int get_road_transition_count() const
	{
		return m_transition_info_ptr->road_vector.size();
	}
	t_rock_terrain_type get_rock_terrain_type() const
	{
		return static_cast<t_rock_terrain_type>(m_rock_terrain_type);
	}
	t_terrain_type get_terrain() const
	{
		return static_cast<t_terrain_type>(m_terrain);
	}
	int get_terrain_subtype() const
	{
		return m_terrain_subtype;
	}
	t_terrain_transition const& get_terrain_transition(int transition_num) const
	{
		assert(transition_num >= 0 && transition_num < m_transition_info_ptr->terrain_vector.size());
		return m_transition_info_ptr->terrain_vector[transition_num];
	}
	int get_terrain_transition_count() const
	{
		return m_transition_info_ptr->terrain_vector.size();
	}
	std::vector<t_terrain_transition> const& get_terrain_transition_vector() const
	{
		return m_transition_info_ptr->terrain_vector;
	}
	t_tile_visibility get_visibility(int team_num) const;
	bool              read(std::streambuf& stream, int version);
	void              set_anti_stealth(int team_num, t_skill_mastery level);
	void              set_road_type(t_road_type new_road_type)
	{
		assert(new_road_type >= 0 && new_road_type < k_road_type_count);
		m_road_type = new_road_type;
	}
	void set_rock_terrain_type(t_rock_terrain_type new_rock_terrain_type)
	{
		assert(new_rock_terrain_type >= 0 && new_rock_terrain_type < k_rock_terrain_type_count);
		m_rock_terrain_type = new_rock_terrain_type;
	}
	void set_rock_terrain_transition(bool has_transition)
	{
		m_has_rock_terrain_transition = has_transition;
	}
	void set_terrain(t_terrain_type new_terrain)
	{
		assert(new_terrain >= 0 && new_terrain < k_terrain_count);
		m_terrain = new_terrain;
	}
	void set_terrain_subtype(int new_subtype)
	{
		assert(new_subtype >= 0 && new_subtype < k_terrain_subtype_max);
		m_terrain_subtype = new_subtype;
	}
	void set_visibility(int team_num, t_tile_visibility visibility, t_skill_mastery anti_stealth);
	// Takes the transitions out of the vectors, which are empty afterwards.
	void swap_transition_vectors(std::vector<t_terrain_transition>& terrain_transitions,
	                             std::vector<t_road_transition>&    road_transitions);
	bool write(std::streambuf& stream) const;
	// The rock covers only a part of the tile.
	bool has_rock_terrain_transition() const
	{
		return m_has_rock_terrain_transition != 0;
	}

protected:
	~t_abstract_tile()
	{
	}

private:
	struct t_transition_info
	{
		std::vector<t_terrain_transition> terrain_vector;
		std::vector<t_road_transition>    road_vector;
	};

	static unsigned long compute_default_visibility_data();

	unsigned                               m_terrain : 5;
	unsigned                               m_terrain_subtype : 1;
	unsigned                               m_road_type : 2;
	unsigned                               m_rock_terrain_type : 2;
	unsigned                               m_has_rock_terrain_transition : 1;
	// The five fields above and this one are one word:
	//
	//      31 29 28 26 25 23 22 20 19 17 16 14 13 11 10 9  8 7  6  5 4     0
	//     +-----+-----+-----+-----+-----+-----+-----+--+----+----+--+-------+
	//     |none |team5|team4|team3|team2|team1|team0|rt|rock|road|st|terrain|
	//     +-----+-----+-----+-----+-----+-----+-----+--+----+----+--+-------+
	//
	// st is the subtype of the terrain and rt the transition of the rock. m_visibility_data begins
	// at bit 11, with three bits for each team, and the last three for who has no team:
	//
	//     0  unexplored
	//     1  explored
	//     2  visible
	//     3 to 7  visible, and the best scout who sees it has the mastery Basic to Grandmaster
	unsigned                               m_visibility_data : 21;
	t_copy_on_write_ptr<t_transition_info> m_transition_info_ptr;
}; // SIZE(t_abstract_tile, 0x8)

VA(0x00414110, 0x1a2)
inline void t_abstract_tile::swap_transition_vectors(std::vector<t_terrain_transition>& terrain_transitions,
                                                     std::vector<t_road_transition>&    road_transitions)
{
	t_copy_on_write_ptr<t_transition_info> info;

	if (!terrain_transitions.empty())
		info->terrain_vector.swap(terrain_transitions);
	if (!road_transitions.empty())
		info->road_vector.swap(road_transitions);
	m_transition_info_ptr = info;
}

int compute_edge_light(int left_height, int right_height);

int const k_max_tile_vertex_height = USHRT_MAX;

class t_abstract_tile_vertex
{
public:
	t_abstract_tile_vertex()
		: m_height(0)
	{
		DATA_AT(0x00ad4174)
		static int const k_default_light = compute_default_light();

		m_light = k_default_light;
	}

	int get_height() const
	{
		return m_height;
	}
	int get_light() const
	{
		return m_light;
	}
	void set_height(int new_height)
	{
		assert(new_height >= 0 && new_height <= k_max_tile_vertex_height);
		m_height = new_height;
	}
	void set_light(int light)
	{
		m_light = light;
	}

protected:
	~t_abstract_tile_vertex()
	{
	}

	unsigned short m_height;
	unsigned short m_light;

private:
	static int compute_default_light();
};

#endif
