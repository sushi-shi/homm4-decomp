// The ground of a tile of the adventure map: its terrain, the transitions to its neighbors and what
// each player can see of it.
//
// Evidence: only what the headers need is described. The debug map has the names of the functions
// and classes.
#ifndef ABSTRACT_TILE_H
#define ABSTRACT_TILE_H

#include <assert.h>
#include <streambuf>
#include <vector>

#include "copy_on_write_ptr.h"

enum t_skill_mastery;

enum t_tile_visibility
{
	k_tile_unexplored,
	k_tile_explored,
	k_tile_visible
};

class t_terrain_transition
{
private:
	unsigned m_data;
};

class t_road_transition
{
private:
	unsigned short m_data;
};

class t_abstract_tile
{
public:
	t_abstract_tile()
		: m_terrain_data(0), m_visibility_data(compute_default_visibility_data())
	{
	}

	t_skill_mastery get_anti_stealth(int player_number) const;
	int             get_road_transition_count() const
	{
		return m_transition_info->road_transitions.size();
	}
	int get_terrain_transition_count() const
	{
		return m_transition_info->terrain_transitions.size();
	}
	t_tile_visibility get_visibility(int player_number) const;
	bool              read(std::streambuf& stream, int version);

protected:
	~t_abstract_tile()
	{
	}

private:
	struct t_transition_info
	{
		std::vector<t_terrain_transition> terrain_transitions;
		std::vector<t_road_transition>    road_transitions;
	};

	static unsigned long compute_default_visibility_data();

	// The terrain, its variant, the road and the rock; the bits of each are not known yet.
	unsigned                               m_terrain_data : 11;
	unsigned                               m_visibility_data : 21;
	t_copy_on_write_ptr<t_transition_info> m_transition_info;
};

class t_abstract_tile_vertex
{
public:
	t_abstract_tile_vertex();

	int get_height() const
	{
		return m_height;
	}

protected:
	unsigned short m_height;
	unsigned short m_light;
};

#endif
