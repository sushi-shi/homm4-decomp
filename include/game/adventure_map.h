// The adventure map with everything on it, and the state of the game.
//
// Evidence: only the members that the units matched so far use are described. The debug map has the
// names of the functions.
#ifndef ADVENTURE_MAP_H
#define ADVENTURE_MAP_H

#include <string>
#include <vector>

#include "abstract_adventure_map.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "player.h"
#include "shroud_transition_map.h"
#include "uncopyable.h"

class t_adventure_ai;
class t_adventure_frame;
class t_adventure_map_window;
class t_hero;
class t_town;

class t_adventure_map : public t_abstract_adventure_map, public t_counted_object, private t_uncopyable
{
public:
	virtual ~t_adventure_map();

	// The number of days since the start of the game.
	int get_day() const
	{
		return m_day;
	}
	t_player const& get_current_player() const;
	t_adventure_ai& get_ai();
	int             get_player_number(t_player_color color) const; // less than 0 if nobody plays the color
	bool            get_boolean_script_variable(std::string const& name, bool& value) const;
	t_adventure_map_window* get_map_window() const;
	t_hero*         get_mapped_hero(std::string const& name); // 0 if the map has no hero of this name
	t_hero const*   get_mapped_hero(std::string const& name) const;
	t_town*         get_mapped_town(std::string const& name);
	t_town const*   get_mapped_town(std::string const& name) const;
	bool            get_numeric_script_variable(std::string const& name, int& value) const;
	bool            is_game_over();
	void            process_continuous_events(t_adventure_frame* frame);
	void            process_triggerable_events(std::string const& name, t_adventure_frame* frame);
	void            remove_by_deletion_marker(std::string const& name); // removes the objects with this marker
	void            set_boolean_script_variable(std::string const& name, bool value);
	void            set_numeric_script_variable(std::string const& name, int value);

	t_player* get_player(t_player_color color) const
	{
		int number = get_player_number(color);

		if (number < 0)
			return 0;
		return m_players[number].get();
	}

private:
	char                                  m_unknown_10[0xdc];
	int                                   m_day;
	char                                  m_unknown_f0[0x54c];
	std::vector<t_counted_ptr<t_player> > m_players;
};

#endif
