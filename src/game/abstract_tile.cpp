#include "precompiled.h"

#include "abstract_tile.h"

#include <math.h>

#include "map_version.h"
#include "terrain.h"
#include "player_color.h"
#include "skill_type.h"
#include "streambuf_operators.h"
#include "tile_size.h"

namespace
{
	// How many bits the state of a tile for one team has: a t_tile_visibility, or for a visible
	// tile also the mastery of the best scout who sees it.
	int const           k_visibility_bits = 3;
	unsigned long const k_visibility_mask = 7;

	// Flat ground has the middle of the two, 0x8000.
	int const k_minimum_light = 0x1555;
	int const k_maximum_light = 0xeaab;

	struct t_out_of_range
	{
	}; // SIZE(t_out_of_range, 0x1)

	template <class t_type, class t_minimum, class t_maximum>
	inline t_type validate_range(t_type value, t_minimum minimum, t_maximum maximum)
	{
		if (value < minimum || value >= maximum)
			throw t_out_of_range();
		return value;
	}

	inline unsigned long get_default_visibility_data()
	{
		return k_tile_visible << (k_max_players * k_visibility_bits);
	}

	inline int get_visibility_state(unsigned long visibility_data, int team_num)
	{
		assert(team_num >= 0 && team_num < k_player_color_count);
		return (visibility_data >> (team_num * k_visibility_bits)) & k_visibility_mask;
	}

	inline t_terrain_type read_terrain_type(std::streambuf& stream, int version)
	{
		t_terrain_type result;

		if (version >= k_tile_version_with_new_terrain_types)
			result = validate_range(static_cast<t_terrain_type>(get<unsigned char>(stream)), 0, k_terrain_count);
		else
			result = translate(validate_range(static_cast<t_old_terrain_type>(get<unsigned char>(stream)), 0, k_old_terrain_count));
		return result;
	}

	unsigned long read_visibility_data(std::streambuf& stream, int version)
	{
		if (version < k_tile_version_with_visibility)
			return get_default_visibility_data();
		if (version >= k_tile_version_with_anti_stealth)
			return get<unsigned long>(stream);

		// Version 3 has two bits for each team, and nothing about stealth.
		unsigned long  result = get_default_visibility_data();
		unsigned short old_data = get<unsigned short>(stream);
		int            shift = 0;

		for (int i = 0; i < k_max_players; i++)
		{
			int state = old_data & 3;

			result |= state << shift;
			old_data >>= 2;
			shift += k_visibility_bits;
		}
		return result;
	}
}

// Without a team: the state behind those of the teams.
VA(0x00413640, 0x2b)
t_skill_mastery t_abstract_tile::get_anti_stealth(int team_num) const
{
	if (team_num < 0)
		team_num = k_max_players;

	int state = get_visibility_state(m_visibility_data, team_num);

	if (state < k_tile_visible)
		return k_mastery_none;
	return static_cast<t_skill_mastery>(state - k_tile_visible - 1);
}

VA(0x00413670, 0x27)
t_tile_visibility t_abstract_tile::get_visibility(int team_num) const
{
	if (team_num < 0)
		team_num = k_max_players;

	int state = get_visibility_state(m_visibility_data, team_num);

	if (state >= k_tile_visible)
		return k_tile_visible;
	return static_cast<t_tile_visibility>(state);
}

VA(0x004136a0, 0x4c)
void t_abstract_tile::set_anti_stealth(int team_num, t_skill_mastery level)
{
	int new_state = level;

	assert(team_num < k_max_players);
	if (team_num < 0)
		team_num = k_max_players;
	assert(team_num >= 0); // the debug build has an assertion here; its condition is ours

	new_state += k_tile_visible + 1;

	unsigned long visibility_data = m_visibility_data;
	int           state = get_visibility_state(visibility_data, team_num);

	if (state >= k_tile_visible)
	{
		assert(new_state > k_tile_visible); // as above
		team_num *= k_visibility_bits;
		visibility_data = m_visibility_data;
		visibility_data &= ~(k_visibility_mask << team_num);
		visibility_data |= new_state << team_num;
		m_visibility_data = visibility_data;
	}
}

// Evidence: team_num becomes the shift. With a local for that the function is three bytes longer
// than in the debug build.
VA(0x004136f0, 0x4d)
void t_abstract_tile::set_visibility(int team_num, t_tile_visibility visibility, t_skill_mastery anti_stealth)
{
	int new_state = anti_stealth;

	assert(team_num < k_max_players);
	assert(visibility >= 0 && visibility < k_tile_visibility_count);
	assert(anti_stealth >= k_mastery_none && anti_stealth < k_skill_mastery_count);
	if (team_num < 0)
		team_num = k_max_players;
	assert(team_num >= 0); // the debug build has an assertion here; its condition is ours

	new_state += k_tile_visible + 1;

	int state = visibility;

	assert(new_state > k_tile_visible); // as above

	unsigned long visibility_data = m_visibility_data;

	if (visibility >= k_tile_visible)
		state = new_state;
	team_num *= k_visibility_bits;
	state <<= team_num;
	visibility_data = (visibility_data & ~(k_visibility_mask << team_num)) | state;
	m_visibility_data = visibility_data;
}

// A saved tile takes 11 bytes, and five more for each terrain and four for each road that reaches
// into it:
//
//      0  1  2  3  4  5             9  10
//     +--+--+--+--+--+-------------+--+----------------+--+----------------+
//     |T |S |R |K |k |  visibility |t | T S id M  each |r | R id M    each |
//     +--+--+--+--+--+-------------+--+----------------+--+----------------+
//
// T and S are a terrain and its subtype, R a road, K the rock, and k tells whether the rock covers
// only a part of the tile. t and r count what follows. id has two bytes and is the number of a
// mask in the set M.
VA(0x00413740, 0x3e3)
bool t_abstract_tile::write(std::streambuf& stream) const
{
	try
	{
		int count;
		int i;

		put<unsigned char>(stream, get_terrain());
		put<unsigned char>(stream, get_terrain_subtype());
		put<unsigned char>(stream, get_road_type());
		put<unsigned char>(stream, get_rock_terrain_type());
		put<unsigned char>(stream, has_rock_terrain_transition());
		put<unsigned long>(stream, m_visibility_data);
		count = get_terrain_transition_count();
		put<unsigned char>(stream, count);
		for (i = 0; i < count; i++)
		{
			t_terrain_transition const& transition = get_terrain_transition(i);

			put<unsigned char>(stream, transition.get_terrain());
			put<unsigned char>(stream, transition.get_terrain_subtype());
			put<unsigned short>(stream, transition.get_id());
			put<unsigned char>(stream, transition.get_mask_set());
		}
		count = get_road_transition_count();
		put<unsigned char>(stream, count);
		for (i = 0; i < count; i++)
		{
			t_road_transition const& transition = get_road_transition(i);

			put<unsigned char>(stream, transition.get_road_type());
			put<unsigned short>(stream, transition.get_id());
			put<unsigned char>(stream, transition.get_mask_set());
		}
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

// Reads the tile into temporary values and changes the tile only if all of them were valid.
// Version 1 brings the rock terrain, version 2 the new numbers of the terrains (older ones are
// translated), version 3 what each team sees with two bits a team, and version 4 the wider form
// that also holds how well a team sees through stealth.
VA(0x00413b30, 0x5dc)
bool t_abstract_tile::read(std::streambuf& stream, int version)
{
	assert(version >= 0 && version <= 4);

	t_terrain_type                    terrain;
	int                               terrain_subtype;
	t_road_type                       road_type;
	t_rock_terrain_type               rock_terrain_type;
	bool                              has_rock_terrain_transition;
	unsigned long                     visibility_data;
	std::vector<t_terrain_transition> terrain_transitions;
	std::vector<t_road_transition>    road_transitions;

	try
	{
		terrain = read_terrain_type(stream, version);
		terrain_subtype = validate_range(get<unsigned char>(stream), 0, get_terrain_subtype_count(terrain));
		road_type = validate_range(static_cast<t_road_type>(get<unsigned char>(stream)), 0, k_road_type_count);
		if (version >= k_tile_version_with_rock_terrain)
		{
			rock_terrain_type
			    = validate_range(static_cast<t_rock_terrain_type>(get<unsigned char>(stream)), 0, k_rock_terrain_type_count);
			has_rock_terrain_transition = get<unsigned char>(stream) != 0;
		}
		else
		{
			rock_terrain_type = k_rock_none;
			has_rock_terrain_transition = false;
		}
		visibility_data = read_visibility_data(stream, version);

		int count = get<unsigned char>(stream);

		terrain_transitions.resize(count);

		std::vector<t_terrain_transition>::iterator terrain_transition = terrain_transitions.begin();

		while (count > 0)
		{
			t_terrain_transition& transition = *terrain_transition;

			transition.set_terrain(read_terrain_type(stream, version));

			int subtype_count = get_terrain_subtype_count(transition.get_terrain());

			transition.set_terrain_subtype(validate_range(get<unsigned char>(stream), 0, subtype_count));
			transition.set_id(get<unsigned short>(stream));
			transition.set_mask_set(get<unsigned char>(stream));
			++terrain_transition;
			count--;
		}
		count = get<unsigned char>(stream);
		road_transitions.resize(count);

		std::vector<t_road_transition>::iterator road_transition = road_transitions.begin();

		while (count > 0)
		{
			t_road_transition& transition = *road_transition;

			transition.set_road_type(
			    validate_range(static_cast<t_road_type>(get<unsigned char>(stream)), 0, k_road_type_count));
			transition.set_id(get<unsigned short>(stream));
			transition.set_mask_set(get<unsigned char>(stream));
			++road_transition;
			count--;
		}
	}
	catch (t_out_of_range const&)
	{
		return false;
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	swap_transition_vectors(terrain_transitions, road_transitions);
	set_terrain(terrain);
	set_terrain_subtype(terrain_subtype);
	set_road_type(road_type);
	set_rock_terrain_type(rock_terrain_type);
	set_rock_terrain_transition(has_rock_terrain_transition);
	m_visibility_data = visibility_data;
	return true;
}

VA(0x004142c0, 0x6)
unsigned long t_abstract_tile::compute_default_visibility_data()
{
	return get_default_visibility_data();
}

VA(0x004142d0, 0xbf)
int t_abstract_tile_vertex::compute_default_light()
{
	return compute_edge_light(0, 0);
}

// The light comes from the right, from halfway up the sky: a slope that falls to the right with 45
// degrees is the lightest, one that rises to the right with 45 degrees or more is the darkest.
//
//      0xeaab |                         *
//      0xb555 |                   *           *
//      0x8000 |             *                       *
//      0x4aaa |       *
//      0x1555 | *
//             +-+-----+-----+-----+-----+-----+-----+--
//              -45  -22.5   0   22.5   45   67.5   90    degrees that the edge falls to the right
//
// Evidence: Complete and the debug build have two copies of k_pi here, and the code uses the second
// one, so the function has its own. The debug build has the numbers 3.0, 4.0 and 54614.0; the
// optimizer makes 0.75 and -54614.0 of them. Its prologue shows that the range is a constant of the
// function.
VA(0x00414390, 0xcb)
int compute_edge_light(int left_height, int right_height)
{
	DATA_AT(0x009709d0)
	static double const k_pi = 3.14159265358979323846;
	static double const k_half_pi = k_pi / 2.0;
	static double const k_two_pi = k_pi * 2.0;
	int const           k_light_range = k_maximum_light - k_minimum_light;
	static double const k_edge_length = 64.0 / sqrt(2.0); // the width of a tile is the diagonal of its square

	double angle = atan2(static_cast<double>(left_height - right_height), k_edge_length) + k_pi * 3.0 / 4.0;

	if (angle > k_pi)
		angle = k_two_pi - angle;
	angle -= k_half_pi;
	if (angle <= 0.0)
		return k_minimum_light;
	return k_minimum_light + static_cast<int>(angle * k_light_range / k_half_pi);
}
