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
	i32 const           k_visibility_bits = 3;
	u32 const k_visibility_mask = 7;

	// Flat ground has the middle of the two, 0x8000.
	i32 const k_minimum_light = 0x1555;
	i32 const k_maximum_light = 0xeaab;

	struct t_out_of_range
	{
	};

	template <class t_type, class t_minimum, class t_maximum>
	inline t_type validate_range(t_type value, t_minimum minimum, t_maximum maximum)
	{
		if (value < minimum || value >= maximum)
			throw t_out_of_range();
		return value;
	}

	inline u32 get_default_visibility_data()
	{
		return k_tile_visible << (k_max_players * k_visibility_bits);
	}

	inline i32 get_visibility_state(u32 visibility_data, i32 team_num)
	{
		assert(team_num >= 0 && team_num < k_player_color_count);
		return (visibility_data >> (team_num * k_visibility_bits)) & k_visibility_mask;
	}

	inline t_terrain_type read_terrain_type(std::streambuf& stream, i32 version)
	{
		t_terrain_type result;

		if (version >= k_tile_version_with_new_terrain_types)
			result = validate_range(static_cast<t_terrain_type>(get<u8>(stream)), 0, k_terrain_count);
		else
			result = translate(validate_range(static_cast<t_old_terrain_type>(get<u8>(stream)), 0, k_old_terrain_count));
		return result;
	}

	u32 read_visibility_data(std::streambuf& stream, i32 version)
	{
		if (version < k_tile_version_with_visibility)
			return get_default_visibility_data();
		if (version >= k_tile_version_with_anti_stealth)
			return get<u32>(stream);

		// Version 3 has two bits for each team, and nothing about stealth.
		u32  result = get_default_visibility_data();
		u16 old_data = get<u16>(stream);
		i32            shift = 0;

		for (i32 i = 0; i < k_max_players; i++)
		{
			i32 state = old_data & 3;

			result |= state << shift;
			old_data >>= 2;
			shift += k_visibility_bits;
		}
		return result;
	}
}

// Without a team: the state behind those of the teams.
t_skill_mastery t_abstract_tile::get_anti_stealth(i32 team_num) const
{
	if (team_num < 0)
		team_num = k_max_players;

	i32 state = get_visibility_state(m_visibility_data, team_num);

	if (state < k_tile_visible)
		return k_mastery_none;
	return static_cast<t_skill_mastery>(state - k_tile_visible - 1);
}

t_tile_visibility t_abstract_tile::get_visibility(i32 team_num) const
{
	if (team_num < 0)
		team_num = k_max_players;

	i32 state = get_visibility_state(m_visibility_data, team_num);

	if (state >= k_tile_visible)
		return k_tile_visible;
	return static_cast<t_tile_visibility>(state);
}

void t_abstract_tile::set_anti_stealth(i32 team_num, t_skill_mastery level)
{
	i32 new_state = level;

	assert(team_num < k_max_players);
	if (team_num < 0)
		team_num = k_max_players;
	assert(team_num >= 0);

	new_state += k_tile_visible + 1;

	u32 visibility_data = m_visibility_data;
	i32           state = get_visibility_state(visibility_data, team_num);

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

void t_abstract_tile::set_visibility(i32 team_num, t_tile_visibility visibility, t_skill_mastery anti_stealth)
{
	i32 new_state = anti_stealth;

	assert(team_num < k_max_players);
	assert(visibility >= 0 && visibility < k_tile_visibility_count);
	assert(anti_stealth >= k_mastery_none && anti_stealth < k_skill_mastery_count);
	if (team_num < 0)
		team_num = k_max_players;
	assert(team_num >= 0);

	new_state += k_tile_visible + 1;

	i32 state = visibility;

	assert(new_state > k_tile_visible); // as above

	u32 visibility_data = m_visibility_data;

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
bool t_abstract_tile::write(std::streambuf& stream) const
{
	try
	{
		i32 count;
		i32 i;

		put<u8>(stream, get_terrain());
		put<u8>(stream, get_terrain_subtype());
		put<u8>(stream, get_road_type());
		put<u8>(stream, get_rock_terrain_type());
		put<u8>(stream, has_rock_terrain_transition());
		put<u32>(stream, m_visibility_data);
		count = get_terrain_transition_count();
		put<u8>(stream, count);
		for (i = 0; i < count; i++)
		{
			t_terrain_transition const& transition = get_terrain_transition(i);

			put<u8>(stream, transition.get_terrain());
			put<u8>(stream, transition.get_terrain_subtype());
			put<u16>(stream, transition.get_id());
			put<u8>(stream, transition.get_mask_set());
		}
		count = get_road_transition_count();
		put<u8>(stream, count);
		for (i = 0; i < count; i++)
		{
			t_road_transition const& transition = get_road_transition(i);

			put<u8>(stream, transition.get_road_type());
			put<u16>(stream, transition.get_id());
			put<u8>(stream, transition.get_mask_set());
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
bool t_abstract_tile::read(std::streambuf& stream, i32 version)
{
	assert(version >= 0 && version <= 4);

	t_terrain_type                    terrain;
	i32                               terrain_subtype;
	t_road_type                       road_type;
	t_rock_terrain_type               rock_terrain_type;
	bool                              has_rock_terrain_transition;
	u32                     visibility_data;
	std::vector<t_terrain_transition> terrain_transitions;
	std::vector<t_road_transition>    road_transitions;

	try
	{
		terrain = read_terrain_type(stream, version);
		terrain_subtype = validate_range(get<u8>(stream), 0, get_terrain_subtype_count(terrain));
		road_type = validate_range(static_cast<t_road_type>(get<u8>(stream)), 0, k_road_type_count);
		if (version >= k_tile_version_with_rock_terrain)
		{
			rock_terrain_type
			    = validate_range(static_cast<t_rock_terrain_type>(get<u8>(stream)), 0, k_rock_terrain_type_count);
			has_rock_terrain_transition = get<u8>(stream) != 0;
		}
		else
		{
			rock_terrain_type = k_rock_none;
			has_rock_terrain_transition = false;
		}
		visibility_data = read_visibility_data(stream, version);

		i32 count = get<u8>(stream);

		terrain_transitions.resize(count);

		std::vector<t_terrain_transition>::iterator terrain_transition = terrain_transitions.begin();

		while (count > 0)
		{
			t_terrain_transition& transition = *terrain_transition;

			transition.set_terrain(read_terrain_type(stream, version));

			i32 subtype_count = get_terrain_subtype_count(transition.get_terrain());

			transition.set_terrain_subtype(validate_range(get<u8>(stream), 0, subtype_count));
			transition.set_id(get<u16>(stream));
			transition.set_mask_set(get<u8>(stream));
			++terrain_transition;
			count--;
		}
		count = get<u8>(stream);
		road_transitions.resize(count);

		std::vector<t_road_transition>::iterator road_transition = road_transitions.begin();

		while (count > 0)
		{
			t_road_transition& transition = *road_transition;

			transition.set_road_type(
			    validate_range(static_cast<t_road_type>(get<u8>(stream)), 0, k_road_type_count));
			transition.set_id(get<u16>(stream));
			transition.set_mask_set(get<u8>(stream));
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

u32 t_abstract_tile::compute_default_visibility_data()
{
	return get_default_visibility_data();
}

i32 t_abstract_tile_vertex::compute_default_light()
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
i32 compute_edge_light(i32 left_height, i32 right_height)
{
	static double const k_pi = 3.14159265358979323846;
	static double const k_half_pi = k_pi / 2.0;
	static double const k_two_pi = k_pi * 2.0;
	i32 const           k_light_range = k_maximum_light - k_minimum_light;
	static double const k_edge_length = 64.0 / sqrt(2.0); // the width of a tile is the diagonal of its square

	double angle = atan2(static_cast<double>(left_height - right_height), k_edge_length) + k_pi * 3.0 / 4.0;

	if (angle > k_pi)
		angle = k_two_pi - angle;
	angle -= k_half_pi;
	if (angle <= 0.0)
		return k_minimum_light;
	return k_minimum_light + static_cast<i32>(angle * k_light_range / k_half_pi);
}
