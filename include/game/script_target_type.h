// Whom an action or an expression of a script is about. The meaning depends on what the script
// belongs to: an army, a hero, a town with its garrison or an object.
//
// Evidence: script_targeting has a case for each value, and the functions that read a target check
// it against the number of values. An assert has the first half of k_script_player_target_...; the
// names of the values follow the keywords of the campaign editor's texts, such as
// script_hero_target_this_army_most_powerful_str and script_player_target_opposing_str.
#ifndef SCRIPT_TARGET_TYPE_H
#define SCRIPT_TARGET_TYPE_H

#include <assert.h>
#include <streambuf>

#include "player_color.h"
#include "script_context_type.h"
#include "streambuf_operators.h"

enum t_script_army_target
{
	k_script_army_target_this,
	k_script_army_target_garrison,
	k_script_army_target_opposing,
	k_script_army_target_count
};

enum t_script_hero_target
{
	k_script_hero_target_this,
	k_script_hero_target_this_army_any,
	k_script_hero_target_garrison_any,
	k_script_hero_target_opposing_army_any,
	k_script_hero_target_this_army_most_powerful,
	k_script_hero_target_garrison_most_powerful,
	k_script_hero_target_opposing_army_most_powerful,
	k_script_hero_target_this_army_least_powerful,
	k_script_hero_target_garrison_least_powerful,
	k_script_hero_target_opposing_army_least_powerful,
	k_script_hero_target_count
};

enum t_script_player_target
{
	k_script_player_target_owner,
	k_script_player_target_current,
	k_script_player_target_opposing,
	k_script_player_target_first_color, // one value for each color follows
	k_script_player_target_count = k_script_player_target_first_color + k_max_players
};

// The hero itself, or all creatures of an army.
enum t_script_stack_target
{
	k_script_stack_target_this,
	k_script_stack_target_this_army,
	k_script_stack_target_garrison,
	k_script_stack_target_opposing_army,
	k_script_stack_target_count
};

// The numbers in maps before version 2, which could not name the current player.
enum t_old_script_player_target
{
	k_old_script_player_target_owner,
	k_old_script_player_target_other,
	k_old_script_player_target_first_color,
	k_old_script_player_target_count = k_old_script_player_target_first_color + k_max_players
};

inline t_player_color get_player_color(t_script_player_target target)
{
	assert(target >= k_script_player_target_first_color && target < k_script_player_target_count);
	return static_cast<t_player_color>(target - k_script_player_target_first_color);
}

inline t_script_player_target translate(t_old_script_player_target target)
{
	if (target > k_old_script_player_target_owner)
		return static_cast<t_script_player_target>(target + 1);
	return static_cast<t_script_player_target>(target);
}

// A map stores a target in one byte. These return false for a value that does not exist.
inline bool read_script_target_from_map(std::streambuf& stream, t_script_army_target& target)
{
	int value = get<unsigned char>(stream);

	if (value < 0 || value >= k_script_army_target_count)
		return false;
	target = static_cast<t_script_army_target>(value);
	return true;
}

inline bool read_script_target_from_map(std::streambuf& stream, t_script_hero_target& target)
{
	int value = get<unsigned char>(stream);

	if (value < 0 || value >= k_script_hero_target_count)
		return false;
	target = static_cast<t_script_hero_target>(value);
	return true;
}

inline bool read_script_target_from_map(std::streambuf& stream, t_script_player_target& target)
{
	int value = get<unsigned char>(stream);

	if (value < 0 || value >= k_script_player_target_count)
		return false;
	target = static_cast<t_script_player_target>(value);
	return true;
}

inline bool read_script_target_from_map(std::streambuf& stream, t_script_stack_target& target)
{
	int value = get<unsigned char>(stream);

	if (value < 0 || value >= k_script_stack_target_count)
		return false;
	target = static_cast<t_script_stack_target>(value);
	return true;
}

template <class t_target>
class t_read_script_target_from_map_helper
{
public:
	static bool read(std::streambuf& stream, int version, t_target& target)
	{
		return read_script_target_from_map(stream, target);
	}
};

template <>
class t_read_script_target_from_map_helper<t_script_player_target>
{
public:
	static bool read(std::streambuf& stream, int version, t_script_player_target& target)
	{
		if (version >= 2)
			return read_script_target_from_map(stream, target);

		int value = get<unsigned char>(stream);

		if (value < 0 || value >= k_old_script_player_target_count)
			return false;
		target = translate(static_cast<t_old_script_player_target>(value));
		return true;
	}
};

template <class t_target>
inline bool read_script_target_from_map(std::streambuf& stream, int version, t_target& target)
{
	return t_read_script_target_from_map_helper<t_target>::read(stream, version, target);
}

// Whether a script of this kind has such a target.
//
//                             hero  army  garrison  opposing  owner  current player
//      hero                    x     x                         x
//      hero and enemy          x     x                 x       x
//      town                                  x                 x
//      town and enemy                        x         x       x
//      town and visitor              x       x                 x
//      placed event                  x                                x
//      global event                                                   x
//      the three quests              x                                x
//      army                          x                         x
//      army and enemy                x                 x       x
//      owned object                                            x      x
//      garrison                              x                 x
//      garrison and enemy                    x         x       x
//      garrison and visitor          x       x                 x
//
// `hero` stands for the hero itself. Each of the three armies (its own, the garrison and the
// opposing one) can be a target as a whole or with one of its heroes: any, the most or the
// least powerful. With the opposing army comes the opposing player. A player can always be
// named by the color, too.
bool is_valid(t_script_context context, t_script_stack_target target);
bool is_valid(t_script_context context, t_script_hero_target target);
bool is_valid(t_script_context context, t_script_army_target target);
bool is_valid(t_script_context context, t_script_player_target target);

#endif
