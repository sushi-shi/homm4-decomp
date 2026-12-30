#include "precompiled.h"

#include "transition_calculator.h"

#include <assert.h>
#include <bitset>
#include <iterator>
#include <stdlib.h>
#include <string.h>
#include <vector>

#include "abstract_adventure_map.h"
#include "abstract_tile.h"
#include "adv_map_point.h"
#include "direction.h"
#include "enum_operators.h"
#include "full_terrain_type.h"
#include "screen_point.h"
#include "shroud_transition_map.h"
#include "tile_size.h"
#include "transition_coordinates.h"

using transition_calculator_details::t_abstract_terrain_map;

namespace
{

// In the order of the terrain list of the map editor.
DATA_AT(0x00996828)
t_terrain_type const k_evaluation_order[k_terrain_count] = {
	k_terrain_river,          k_terrain_lava,          k_terrain_ice,           k_terrain_water,
	k_terrain_grass,          k_terrain_rough,         k_terrain_swamp,         k_terrain_volcanic,
	k_terrain_snow,           k_terrain_sand,          k_terrain_dirt,          k_terrain_subterranean,
	k_terrain_special_all,    k_terrain_special_life,  k_terrain_special_order, k_terrain_special_death,
	k_terrain_special_chaos,  k_terrain_special_nature, k_terrain_special_combat
};

// The sets of masks stand in four groups, in the order of the names in transitions.cpp. The sets of
// a group differ only in the shape of the edge.
int const k_mask_sets_per_group = 5;
int const k_first_water_to_land_set = 0;
int const k_first_land_to_water_set = k_mask_sets_per_group;
int const k_first_road_set = 2 * k_mask_sets_per_group;
int const k_first_land_set = 3 * k_mask_sets_per_group;

int const k_half_tile_width = k_adventure_tile_width / 2;
int const k_half_tile_height = k_adventure_tile_height / 2;

int const k_tile_code_count = 256; // the other codes stand for corners
int const k_corner_count = 4;

// The numbers of the masks by the codes of the transitions.
std::vector<unsigned char> g_transition_ids[k_tile_code_count];
unsigned char              g_corner_transitions[k_corner_count];

// The numbers of the transitions around a tile, of one byte for each kind of terrain.
class t_terrain_mask_code_array
{
public:
	void clear()
	{
		memset(m_codes, 0, sizeof(m_codes));
	}
	unsigned char& operator[](t_full_terrain_type type)
	{
		return m_codes[type.get_type()][type.get_subtype()];
	}

private:
	unsigned char m_codes[k_terrain_count][2];
};

class t_road_mask_code_array
{
public:
	void clear()
	{
		memset(m_codes, 0, sizeof(m_codes));
	}
	unsigned char& operator[](t_road_type index)
	{
		assert(index >= 0 && index < k_road_type_count);
		return m_codes[index];
	}

private:
	unsigned char m_codes[k_road_type_count];
};

class t_shroud_mask_code_array
{
public:
	void clear()
	{
		memset(m_codes, 0, sizeof(m_codes));
	}
	unsigned char& operator[](t_tile_visibility index)
	{
		assert(index >= 0 && index < k_tile_visibility_count);
		return m_codes[index];
	}

private:
	unsigned char m_codes[k_tile_visibility_count];
};

void initialize_transition_ids()
{
	static bool is_first_call = true;

	if (!is_first_call)
		return;

	int i = 0;
	int id = 0;

	while (k_transition_coordinates[i][k_transition_column_left] >= 0)
	{
		int code = translate_transition_code(k_transition_coordinates[i][k_transition_column_code]);

		if (code >= k_tile_code_count)
			g_corner_transitions[code - k_tile_code_count] = id++;
		else if (g_transition_ids[code].size() == 0)
			g_transition_ids[code].push_back(id++);
		i++;
	}
	is_first_call = false;
}

inline int select_water_to_land_set()
{
	return rand() % k_mask_sets_per_group;
}

inline int select_land_to_water_set()
{
	return rand() % k_mask_sets_per_group + k_first_land_to_water_set;
}

inline int select_land_set()
{
	return rand() % k_mask_sets_per_group + k_first_land_set;
}

inline int select_road_set()
{
	return rand() % k_mask_sets_per_group + k_first_road_set;
}

// The set of masks for a transition into a tile of the first kind from one of the second kind.
VA(0x008c1780, 0x25e)
int choose_set(t_full_terrain_type center, t_full_terrain_type neighbor)
{
	typedef std::bitset<k_terrain_count> t_terrain_set;

	static t_terrain_set const water_terrains = (t_terrain_set(1) << k_terrain_water)
	                                              | (t_terrain_set(1) << k_terrain_swamp)
	                                              | (t_terrain_set(1) << k_terrain_river)
	                                              | (t_terrain_set(1) << k_terrain_lava)
	                                              | (t_terrain_set(1) << k_terrain_ice);

	if (center.get_type() == neighbor.get_type())
	{
		if (center.get_subtype() < neighbor.get_subtype())
			return select_land_to_water_set();
		return select_water_to_land_set();
	}
	if (water_terrains[center])
		return select_land_to_water_set();
	if (water_terrains[neighbor])
		return select_water_to_land_set();
	return select_land_set();
}

int choose_set(t_road_type center, t_road_type neighbor)
{
	if (center != k_road_none && neighbor != k_road_none)
	{
		if (center < neighbor)
			return select_land_to_water_set();
		return select_water_to_land_set();
	}
	return select_road_set();
}

int choose_set(t_tile_visibility center, t_tile_visibility neighbor)
{
	if (center < neighbor)
		return select_land_to_water_set();
	return select_water_to_land_set();
}

// Moves a point outside of the map to the nearest cell of the map.
//
// On the screen row + column grows downwards and column - row to the right, by one for each half of
// a tile. The view is a rectangle around the center of the map. A point beyond one of its edges
// comes back in whole tiles, by the step (row, column) that stands there:
//
//                          (+1, +1)
//                 +------------------------+   row + column = first
//                 |                        |
//       (-1, +1)  |        the view        |  (+1, -1)
//                 |                        |
//                 +------------------------+   row + column = last
//                          (-1, -1)
//            column - row             column - row
//              = first                  = last
VA(0x008c19f0, 0x112)
void clamp_to_map(int size, t_screen_point const& view_size, t_map_point_2d& point)
{
	int sum = point.row + point.column;
	int difference = point.column - point.row;
	// Chosen for the match, not proven: the debug build has 30 bytes more in this function, as five
	// sums kept in locals have; which ones, and the names, are ours.
	int map_height = size * k_adventure_tile_height;
	int top = (map_height - view_size.y) / 2;
	int first = top / k_half_tile_height - 1;

	if (sum < first)
	{
		int excess = first - sum;
		int distance = (excess + 1) / 2;

		point.row += distance;
		point.column += distance;
	}
	else
	{
		int last = (view_size.y + top + k_half_tile_height - 1) / k_half_tile_height - 1;

		if (sum > last)
		{
			int excess = sum - last;
			int distance = (excess + 1) / 2;

			point.row -= distance;
			point.column -= distance;
		}
	}

	int left = -(view_size.x / 2);

	first = (left - (k_half_tile_width - 1)) / k_half_tile_width;
	if (difference < first)
	{
		int excess = first - difference;
		int distance = (excess + 1) / 2;

		point.row -= distance;
		point.column += distance;
	}
	else
	{
		int last = (view_size.x + left + k_half_tile_width - 1) / k_half_tile_width;

		if (difference > last)
		{
			int excess = difference - last;
			int distance = (excess + 1) / 2;

			point.row += distance;
			point.column -= distance;
		}
	}
	if (point.row < 0)
		point.row = 0;
	else if (point.row >= size)
		point.row = size - 1;
	if (point.column < 0)
		point.column = 0;
	else if (point.column >= size)
		point.column = size - 1;
}

template <class t_map>
void clamp_to_map(t_map const& map, t_map_point_2d& point)
{
	if (!map.is_valid(point))
	{
		clamp_to_map(map.get_size(), map.get_view_size(), point);
		if (!map.is_valid(point))
		{
			int row_start = map.get_row_start(point.row);

			if (point.column < row_start)
				point.column = row_start;
			else
			{
				int row_end = map.get_row_end(point.row);

				if (point.column >= row_end)
					point.column = row_end - 1;
			}
		}
	}
}

// All terrains and variants, in the order in which their transitions are drawn.
VA(0x008c1b10, 0x183)
std::vector<t_full_terrain_type> const& get_terrain_evaluation_type_vector()
{
	static std::vector<t_full_terrain_type> types;
	static bool                             is_first_time = true;

	if (is_first_time)
	{
		for (int i = 0; i < k_terrain_count; i++)
		{
			t_terrain_type terrain = k_evaluation_order[i];
			int            subtype_count = get_terrain_subtype_count(terrain);

			for (int subtype = 0; subtype < subtype_count; subtype++)
				types.push_back(t_full_terrain_type(terrain, subtype));
		}
		std::vector<t_full_terrain_type>(types).swap(types);
		is_first_time = false;
	}
	return types;
}

// What the calculator has to know of the terrains, the roads and the shroud.
struct t_terrain_transition_traits_base
{
	typedef t_abstract_terrain_map t_map;
	typedef t_abstract_tile const* t_tile;

	// The tile beside the point. At the border of the map the next tile of the map takes its place.
	static t_abstract_tile const* get_tile(t_abstract_terrain_map const& map, t_level_map_point_2d const& point,
	                                       t_direction direction);
};

struct t_terrain_transition_traits : public t_terrain_transition_traits_base
{
	typedef t_terrain_mask_code_array t_mask_code_array;
	typedef t_terrain_transition      t_transition;
	typedef t_full_terrain_type       t_type;

	static int get_evaluation_type_count()
	{
		static std::vector<t_full_terrain_type> const& k_type_vector = get_terrain_evaluation_type_vector();

		return k_type_vector.size();
	}
	static t_full_terrain_type get_evaluation_type(int evaluation_num)
	{
		static std::vector<t_full_terrain_type> const& k_type_vector = get_terrain_evaluation_type_vector();

		assert(evaluation_num >= 0 && evaluation_num < k_type_vector.size());
		return k_type_vector[evaluation_num];
	}
	static t_full_terrain_type get_type(t_abstract_tile const* tile);
	static t_full_terrain_type get_type(t_terrain_transition const& transition);
	static void                set_type(t_terrain_transition& transition, t_full_terrain_type type)
	{
		transition.set_terrain(type);
		transition.set_terrain_subtype(type.get_subtype());
	}
};

struct t_road_transition_traits : public t_terrain_transition_traits_base
{
	typedef t_road_mask_code_array t_mask_code_array;
	typedef t_road_transition      t_transition;
	typedef t_road_type            t_type;

	static int get_evaluation_type_count()
	{
		return k_road_type_count;
	}
	static t_road_type get_evaluation_type(int evaluation_num)
	{
		assert(evaluation_num >= 0 && evaluation_num < k_road_type_count);
		return static_cast<t_road_type>(k_road_type_count - evaluation_num - 1);
	}
	static t_road_type get_type(t_abstract_tile const* tile);
	static t_road_type get_type(t_road_transition const& transition);
	static void        set_type(t_road_transition& transition, t_road_type type)
	{
		transition.set_road_type(type);
	}
};

// A map as a team sees it.
struct t_shroud_map
{
	t_abstract_adventure_map const* map;
	int                             team;
};

struct t_shroud_tile
{
	t_shroud_tile()
	{
	}
	t_shroud_tile(t_abstract_adventure_tile const* new_tile, int new_team)
	{
		tile_ptr = new_tile;
		team = new_team;
	}

	t_abstract_adventure_tile const* tile_ptr;
	int                              team;
};

struct t_shroud_transition_traits
{
	typedef t_shroud_map             t_map;
	typedef t_shroud_mask_code_array t_mask_code_array;
	typedef t_shroud_tile            t_tile;
	typedef t_shroud_transition      t_transition;
	typedef t_tile_visibility        t_type;

	static int get_evaluation_type_count()
	{
		return k_tile_visibility_count;
	}
	static t_tile_visibility get_evaluation_type(int evaluation_num)
	{
		assert(evaluation_num >= 0 && evaluation_num < k_tile_visibility_count);
		return static_cast<t_tile_visibility>(evaluation_num);
	}
	static t_shroud_tile     get_tile(t_shroud_map const& map, t_level_map_point_2d const& point, t_direction direction);
	static t_tile_visibility get_type(t_shroud_tile tile);
	static t_tile_visibility get_type(t_shroud_transition const& transition);
	static void              set_type(t_shroud_transition& transition, t_tile_visibility type)
	{
		transition.set_visibility(type);
	}
};

VA(0x008c1cc0, 0xb3)
t_abstract_tile const* t_terrain_transition_traits_base::get_tile(t_abstract_terrain_map const& map,
                                                                  t_level_map_point_2d const& point, t_direction direction)
{
	assert(direction >= 0 && direction < k_direction_count);

	t_level_map_point_2d neighbor = point + get_direction_offset(direction);

	clamp_to_map(map, neighbor);
	return &map.get_tile(neighbor);
}

VA(0x008c1d80, 0xd8)
t_shroud_tile t_shroud_transition_traits::get_tile(t_shroud_map const& map, t_level_map_point_2d const& point,
                                                   t_direction direction)
{
	assert(map.map != NULL);
	assert(direction >= 0 && direction < k_direction_count);

	t_level_map_point_2d neighbor = point + get_direction_offset(direction);

	clamp_to_map(*map.map, neighbor);
	return t_shroud_tile(&map.map->get_tile(neighbor), map.team);
}

// Of two terrains the one with the higher number reaches into the other one.
//
// From the lowest to the highest:
//
//      river < lava < ice < water < swamp < grass < rough < volcanic < snow < sand < dirt
//        < subterranean < special_all < life < order < death < chaos < nature < combat
//
// Of the two variants of a terrain the first one is higher.
VA(0x008c2300, 0x16)
inline int get_edge_priority(t_full_terrain_type type)
{
	DATA_AT(0x00996884)
	static int const k_edge_priority[k_terrain_count] =
	{
		4, 6, 7, 5, 8, 9, 10, 11, 12, 1, 2, 3, 13, 14, 15, 16, 17, 18, 19
	};

	return k_edge_priority[type] * 3 - type.get_subtype() - 1;
}

inline int get_edge_priority(t_road_type type)
{
	assert(type >= 0 && type < k_road_type_count);
	return k_road_type_count - type - 1;
}

inline int get_edge_priority(t_tile_visibility visibility)
{
	assert(visibility >= 0 && visibility < k_tile_visibility_count);
	return visibility;
}

// The one with the higher number is not cut in two where the tiles of a square belong
// to two terrains crosswise.
//
// Here A and B meet in one point. The higher one goes on over it and parts the other.
//
//               /\
//              /A \
//             /\  /\
//            /B \/B \
//            \  /\  /
//             \/  \/
//              \A /
//               \/
//
// The order is that of the edges, but the three kinds of rivers are the highest
// here and not the lowest:
//
//      water < swamp < grass < rough < volcanic < snow < sand < dirt < subterranean
//        < special_all < life < order < death < chaos < nature < combat < river < lava < ice
VA(0x008c2320, 0x16)
inline int get_diagonal_priority(t_full_terrain_type type)
{
	DATA_AT(0x009968d0)
	static int const k_diagonal_priority[k_terrain_count] =
	{
		1, 3, 4, 2, 5, 6, 7, 8, 9, 17, 18, 19, 10, 11, 12, 13, 14, 15, 16
	};

	return k_diagonal_priority[type] * 3 - type.get_subtype() - 1;
}

inline int get_diagonal_priority(t_road_type type)
{
	assert(type >= 0 && type < k_road_type_count);
	return type;
}

inline int get_diagonal_priority(t_tile_visibility visibility)
{
	assert(visibility >= 0 && visibility < k_tile_visibility_count);
	return k_tile_visibility_count - visibility - 1;
}

// The first set of the group that a set belongs to.
inline int mask_group(int mask_set)
{
	if (mask_set >= k_first_water_to_land_set && mask_set < k_first_land_to_water_set)
		return k_first_water_to_land_set;
	if (mask_set >= k_first_land_to_water_set && mask_set < k_first_road_set)
		return k_first_land_to_water_set;
	if (mask_set >= k_first_road_set && mask_set < k_first_land_set)
		return k_first_road_set;
	return k_first_land_set;
}

inline bool same_group(int left, int right)
{
	return mask_group(left) == mask_group(right);
}

inline t_full_terrain_type t_terrain_transition_traits::get_type(t_abstract_tile const* tile)
{
	assert(tile != 0);
	return t_full_terrain_type(tile->get_terrain(), tile->get_terrain_subtype());
}

inline t_full_terrain_type t_terrain_transition_traits::get_type(t_terrain_transition const& transition)
{
	return t_full_terrain_type(transition.get_terrain(), transition.get_terrain_subtype());
}

inline t_road_type t_road_transition_traits::get_type(t_abstract_tile const* tile)
{
	assert(tile != 0);
	return tile->get_road_type();
}

inline t_road_type t_road_transition_traits::get_type(t_road_transition const& transition)
{
	return transition.get_road_type();
}

inline t_tile_visibility t_shroud_transition_traits::get_type(t_shroud_tile tile)
{
	assert(tile.tile_ptr != 0);
	return tile.tile_ptr->get_visibility(tile.team);
}

inline t_tile_visibility t_shroud_transition_traits::get_type(t_shroud_transition const& transition)
{
	return transition.get_visibility();
}

// What the calculators for the terrain and for the roads of a tile share.
template <class t_tile>
class t_calculator_base_base
{
protected:
	int    m_diagonal_priority; // of the tile
	int    m_edge_priority;
	int    m_left_priority;
	int    m_corner_priority;
	int    m_right_priority;
	int    m_shift; // of the bits of the corner that is looked at
	t_tile m_tile;
};

// Goes around the four corners of a tile. The tile across the corner and the two beside it decide
// what reaches into the tile there. The code of a transition has two bits for each corner: from the
// left, from the right or from both sides. What only touches the corner is a transition of its own.
//
// At corner 0, the east one, `l` is the tile on the left, `r` the tile on the right and `c` the one
// across the corner of the tile T. Then it is the turn of the south, the west and the north.
//
//              3
//             / \     /
//            /   \ l /
//           /     \ /
//          2   T   0   c
//           \     / \
//            \   / r \
//             \ /     \
//              1
//
//      bits of the code    7 6    5 4    3 2    1 0
//      corner               3      2      1      0     1 from l, 2 from r, 3 from both
template <class t_traits>
class t_calculator_base : public virtual t_calculator_base_base<typename t_traits::t_tile>
{
public:
	typedef typename t_traits::t_map             t_map;
	typedef typename t_traits::t_mask_code_array t_mask_code_array;
	typedef typename t_traits::t_tile            t_tile;
	typedef typename t_traits::t_transition      t_transition;
	typedef typename t_traits::t_type            t_type;

protected:
	// Keeps the shapes of the edges that have not changed.
	static void merge_equivalent_transitions(std::vector<t_transition> const& old_transitions,
	                                         std::vector<t_transition>&       new_transitions);
	static bool transition_vectors_differ(std::vector<t_transition> const& left, std::vector<t_transition> const& right);

	// m_tile must be set.
	void calculate_transitions(t_map const& map, t_level_map_point_2d const& point, std::vector<t_transition>& transitions);

private:
	enum t_edge
	{
		k_edge_left = 1,
		k_edge_right = 2,
		k_edge_both = 3,
		k_edge_corner = 4
	};

	void add_transition(t_type type, int edge);
	void corner_is_same();
	void left_is_same();
	void left_matches_right();
	void right_is_same();
	void write_transitions(std::vector<t_transition>& transitions);

	t_type                    m_type;
	t_type                    m_left_type;
	t_type                    m_corner_type;
	t_type                    m_right_type;
	t_mask_code_array         m_mask_codes;
	std::vector<t_transition> m_transitions; // the corners
};

template <class t_traits>
void t_calculator_base<t_traits>::merge_equivalent_transitions(std::vector<t_transition> const& old_transitions,
                                                               std::vector<t_transition>&       new_transitions)
{
	std::vector<t_transition>::iterator       transition;
	std::vector<t_transition>::const_iterator old_transition;

	for (transition = new_transitions.begin(); transition != new_transitions.end(); transition++)
	{
		for (old_transition = old_transitions.begin(); old_transition != old_transitions.end(); old_transition++)
		{
			if (t_traits::get_type(*transition) == t_traits::get_type(*old_transition)
			    && transition->get_id() == old_transition->get_id()
			    && same_group(transition->get_mask_set(), old_transition->get_mask_set()))
			{
				transition->set_mask_set(old_transition->get_mask_set());
				break;
			}
		}
	}
}

template <class t_traits>
bool t_calculator_base<t_traits>::transition_vectors_differ(std::vector<t_transition> const& left,
                                                            std::vector<t_transition> const& right)
{
	if (left.size() != right.size())
		return true;

	std::vector<t_transition>::const_iterator left_transition = left.begin();
	std::vector<t_transition>::const_iterator right_transition = right.begin();

	for (; left_transition != left.end(); left_transition++, right_transition++)
	{
		if (t_traits::get_type(*left_transition) != t_traits::get_type(*right_transition)
		    || left_transition->get_id() != right_transition->get_id())
			return true;
	}
	return false;
}

template <class t_traits>
void t_calculator_base<t_traits>::calculate_transitions(t_map const& map, t_level_map_point_2d const& point,
                                                        std::vector<t_transition>& transitions)
{
	t_direction direction;

	m_type = t_traits::get_type(m_tile);
	m_diagonal_priority = get_diagonal_priority(m_type);
	m_edge_priority = get_edge_priority(m_type);
	m_shift = 0;
	m_transitions.clear();
	m_mask_codes.clear();
	for (direction = k_direction_east; direction < k_direction_count; enum_incr(direction, 2), m_shift += 2)
	{
		t_tile left_tile = t_traits::get_tile(map, point, counter_clockwise(direction, 1));
		t_tile corner_tile = t_traits::get_tile(map, point, direction);
		t_tile right_tile = t_traits::get_tile(map, point, clockwise(direction, 1));

		m_left_type = t_traits::get_type(left_tile);
		m_left_priority = get_edge_priority(m_left_type);
		m_corner_type = t_traits::get_type(corner_tile);
		m_corner_priority = get_edge_priority(m_corner_type);
		m_right_type = t_traits::get_type(right_tile);
		m_right_priority = get_edge_priority(m_right_type);
		if (m_left_type == m_type)
			left_is_same();
		else if (m_right_type == m_type)
			right_is_same();
		else if (m_corner_type == m_type)
			corner_is_same();
		else if (m_left_type == m_right_type)
			left_matches_right();
		else
		{
			if (m_left_priority > m_edge_priority)
				add_transition(m_left_type, k_edge_left);
			if (m_right_priority > m_edge_priority)
				add_transition(m_right_type, k_edge_right);
			if (m_corner_priority > m_edge_priority && m_corner_priority > m_left_priority
			    && m_corner_priority > m_right_priority)
				add_transition(m_corner_type, k_edge_corner);
		}
	}
	write_transitions(transitions);
}

template <class t_traits>
void t_calculator_base<t_traits>::add_transition(t_type type, int edge)
{
	if (edge == k_edge_corner)
	{
		t_transition transition;

		t_traits::set_type(transition, type);
		transition.set_id(g_corner_transitions[m_shift / 2]);
		transition.set_mask_set(choose_set(m_type, type));
		m_transitions.push_back(transition);
	}
	else
		m_mask_codes[type] |= edge << m_shift;
}

template <class t_traits>
void t_calculator_base<t_traits>::corner_is_same()
{
	if (get_diagonal_priority(m_right_type) < m_diagonal_priority && get_diagonal_priority(m_left_type) < m_diagonal_priority)
		return;
	if (m_left_type == m_right_type)
	{
		add_transition(m_left_type, k_edge_both);
		return;
	}
	if (m_left_priority > m_edge_priority)
		add_transition(m_left_type, k_edge_left);
	if (m_right_priority > m_edge_priority)
		add_transition(m_right_type, k_edge_right);
}

template <class t_traits>
void t_calculator_base<t_traits>::left_is_same()
{
	if (m_right_type == m_type)
		return;
	if (m_corner_type == m_type)
		return;
	if (m_right_priority > m_edge_priority)
		add_transition(m_right_type, k_edge_right);
	if (m_corner_type != m_right_type)
	{
		if (m_corner_priority > m_right_priority)
		{
			if (m_corner_priority > m_edge_priority)
				add_transition(m_corner_type, k_edge_corner);
		}
	}
}

template <class t_traits>
void t_calculator_base<t_traits>::left_matches_right()
{
	if (m_left_type == m_corner_type)
	{
		add_transition(m_left_type, k_edge_both);
		return;
	}
	if (get_diagonal_priority(m_left_type) > m_diagonal_priority
	    && get_diagonal_priority(m_left_type) > get_diagonal_priority(m_corner_type))
	{
		add_transition(m_left_type, k_edge_both);
		return;
	}
	if (m_left_priority > m_edge_priority)
		add_transition(m_left_type, k_edge_both);
	if (m_corner_priority > m_edge_priority && m_corner_priority > m_left_priority)
		add_transition(m_corner_type, k_edge_corner);
}

template <class t_traits>
void t_calculator_base<t_traits>::right_is_same()
{
	if (m_corner_type == m_type)
		return;
	if (m_left_priority > m_edge_priority)
		add_transition(m_left_type, k_edge_left);
	if (m_corner_type != m_left_type)
	{
		if (m_corner_priority > m_left_priority)
		{
			if (m_corner_priority > m_edge_priority)
				add_transition(m_corner_type, k_edge_corner);
		}
	}
}

template <class t_traits>
void t_calculator_base<t_traits>::write_transitions(std::vector<t_transition>& transitions)
{
	std::vector<t_transition> result;
	int                       count = t_traits::get_evaluation_type_count();

	for (int i = 0; i < count; i++)
	{
		t_type type = t_traits::get_evaluation_type(i);

		if (m_mask_codes[type] == 0)
			continue;

		int                               code = m_mask_codes[type];
		std::vector<unsigned char> const& ids = g_transition_ids[code];

		result.push_back(t_transition());

		t_transition& transition = result.back();

		t_traits::set_type(transition, type);
		transition.set_id(ids[0]);
		transition.set_mask_set(choose_set(m_type, type));
	}
	if (!m_transitions.empty())
	{
		result.reserve(result.size() + m_transitions.size());
		std::copy(m_transitions.begin(), m_transitions.end(), std::back_inserter(result));
	}
	transitions.swap(result);
}

}

class t_transition_calculator::t_impl : public t_calculator_base<t_terrain_transition_traits>,
                                        public t_calculator_base<t_road_transition_traits>
{
public:
	t_impl();

	bool set_transitions(t_abstract_terrain_map& map, t_level_map_point_2d const& point);

private:
	typedef t_calculator_base<t_terrain_transition_traits> t_terrain_calculator;
	typedef t_calculator_base<t_road_transition_traits>    t_road_calculator;
};

t_transition_calculator::t_impl::t_impl()
{
	initialize_transition_ids();
}

VA(0x008c1e90, 0x470)
bool t_transition_calculator::t_impl::set_transitions(t_abstract_terrain_map& map, t_level_map_point_2d const& point)
{
	if (!map.is_valid(point))
		return false;
	m_tile = &map.get_const_tile(point);

	std::vector<t_terrain_transition> terrain_transitions;
	std::vector<t_road_transition>    road_transitions;

	t_terrain_calculator::calculate_transitions(map, point, terrain_transitions);
	t_road_calculator::calculate_transitions(map, point, road_transitions);

	std::vector<t_terrain_transition> const& old_terrain_transitions = m_tile->get_terrain_transition_vector();
	std::vector<t_road_transition> const&    old_road_transitions = m_tile->get_road_transition_vector();
	bool terrain_differs = t_terrain_calculator::transition_vectors_differ(old_terrain_transitions, terrain_transitions);
	bool road_differs = t_road_calculator::transition_vectors_differ(old_road_transitions, road_transitions);

	if (!terrain_differs && !road_differs)
		return false;
	if (terrain_differs)
		t_terrain_calculator::merge_equivalent_transitions(old_terrain_transitions, terrain_transitions);
	else
		std::copy(old_terrain_transitions.begin(), old_terrain_transitions.end(), terrain_transitions.begin());
	if (road_differs)
		t_road_calculator::merge_equivalent_transitions(old_road_transitions, road_transitions);
	else
		std::copy(old_road_transitions.begin(), old_road_transitions.end(), road_transitions.begin());

	t_abstract_tile& tile = map.get_tile(point);

	tile.swap_transition_vectors(terrain_transitions, road_transitions);
	return true;
}

VA(0x008c2360, 0x11e)
t_transition_calculator::t_transition_calculator()
	: m_impl(new t_impl)
{
}

VA(0x008c2480, 0x47)
t_transition_calculator::~t_transition_calculator()
{
}

VA(0x008c24d0, 0x14)
bool t_transition_calculator::do_set_transitions(t_abstract_terrain_map& map, t_level_map_point_2d const& point)
{
	return m_impl->set_transitions(map, point);
}

class t_shroud_transition_calculator::t_impl : public t_calculator_base<t_shroud_transition_traits>
{
public:
	t_impl();

	bool set_transitions(t_abstract_adventure_map& map, int team, t_level_map_point_2d const& point);
};

t_shroud_transition_calculator::t_impl::t_impl()
{
	initialize_transition_ids();
}

VA(0x008c2520, 0x327)
bool t_shroud_transition_calculator::t_impl::set_transitions(t_abstract_adventure_map& map, int team,
                                                             t_level_map_point_2d const& point)
{
	if (!map.is_valid(point))
		return false;

	t_shroud_transition_map const* transition_map = map.get_const_shroud_transition_map_ptr(team);

	if (transition_map == NULL)
		return false;
	m_tile = t_shroud_tile(&map.get_const_tile(point), team);

	t_shroud_map                     shroud_map = { &map, team };
	std::vector<t_shroud_transition> transitions;

	calculate_transitions(shroud_map, point, transitions);

	std::vector<t_shroud_transition> const& old_transitions = transition_map->get_transitions(point);

	if (!transition_vectors_differ(old_transitions, transitions))
		return false;
	merge_equivalent_transitions(old_transitions, transitions);
	map.get_shroud_transition_map_ptr(team)->take_transitions(point, transitions);
	return true;
}

VA(0x008c29e0, 0x103)
t_shroud_transition_calculator::t_shroud_transition_calculator()
	: m_impl(new t_impl)
{
}

VA(0x008c2af0, 0x36)
t_shroud_transition_calculator::~t_shroud_transition_calculator()
{
}

VA(0x008c2b30, 0x19)
bool t_shroud_transition_calculator::set_transitions(t_abstract_adventure_map& map, int team,
                                                     t_level_map_point_2d const& point)
{
	return m_impl->set_transitions(map, team, point);
}
