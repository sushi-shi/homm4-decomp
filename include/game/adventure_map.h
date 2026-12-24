// The adventure map with everything on it, and the state of the game.
//
// Evidence: only the members that the units matched so far use are described. The debug map has the
// names of the functions.
#ifndef ADVENTURE_MAP_H
#define ADVENTURE_MAP_H

#include <exception>
#include <map>
#include <string>
#include <vector>

#include "abstract_adventure_map.h"
#include "adventure_tile.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "default_heroes.h"
#include "difficulty.h"
#include "isometric_map.h"
#include "path_search_type.h"
#include "player.h"
#include "shroud_transition_map.h"
#include "skill_set.h"
#include "uncopyable.h"

class t_adventure_ai;
class t_adventure_frame;
class t_adventure_map_window;
class t_adventure_object;
class t_army;
class t_ownable_garrisonable_adv_object;
class t_hero;
class t_owned_adv_object;
class t_respawn_point;
class t_town;

class t_adventure_map : public t_abstract_adventure_map, public t_counted_object, private t_uncopyable
{
public:
	// The player has been told already why the map cannot be read.
	class t_read_failure_no_message : public std::exception
	{
	};

	virtual ~t_adventure_map();

	// The number of days since the start of the game.
	int get_day() const
	{
		return m_day;
	}
	unsigned int    get_event_tick() const; // counts the turns of the players
	void            increment_event_tick();
	bool            record_replay_shroud(t_memory_buffer& terrain, t_memory_buffer& shroud);
	void            update_event_buffer();
	t_player const& get_current_player() const;
	t_player&       get_current_player();
	t_adventure_ai& get_ai();
	t_player& get_local_player() const
	{
		return *m_players[m_local_player];
	}
	void            add(t_army* army);
	void            add(t_ownable_garrisonable_adv_object* garrison);
	void            add_respawn_point(t_respawn_point const& point);
	void            cache_adventure_object_state(t_adventure_object* object);
	void            add_mapped_name(std::string const& name, t_hero* hero);
	t_skill_set const& get_allowed_skills() const
	{
		return m_allowed_skills;
	}
	t_default_hero  get_generic_hero(int portrait_id) const
	{
		return m_default_heroes.get_generic(portrait_id);
	}
	std::vector<t_default_hero> get_unused_heroes(t_hero_class hero_class, bool is_male) const
	{
		return m_default_heroes.get_unused(hero_class, is_male);
	}
	bool            is_hero_portrait_used(int portrait_id) const
	{
		return m_default_heroes.is_portrait_used(portrait_id);
	}
	void            record_hero_usage(int biography_id, int portrait_id)
	{
		m_default_heroes.use(biography_id, portrait_id);
	}
	int             get_or_add_player_number(t_player_color color);
	std::string     get_random_name(t_qualified_adv_object_type const& type); // for an object of the type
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
	bool            record_set_owner_event(t_owned_adv_object* object, int player_number);
	bool            record_update_event(t_adventure_object* object, bool unknown);
	bool            record_teleport_event(t_adventure_object* object, t_adv_map_point from, t_level_map_point_2d to);
	void            remove(t_army* army);
	void            remove(t_ownable_garrisonable_adv_object* garrison);
	void            set_loss_condition_string(t_player_color color, std::string const& text)
	{
		m_loss_condition_strings[color] = text;
	}
	void            set_numeric_script_variable(std::string const& name, int value);
	void            set_standard_victory_condition(bool value)
	{
		m_standard_victory_condition = value;
	}
	void            set_victory_condition_string(t_player_color color, std::string const& text)
	{
		m_victory_condition_strings[color] = text;
	}

	t_adventure_object& get_adv_object(int number)
	{
		return *m_objects[number].object;
	}
	t_adventure_object* get_object_by_global_id(unsigned int id)
	{
		if (id == 0)
			return 0;

		t_global_id_map::iterator result = m_global_ids.find(id);

		if (result == m_global_ids.end())
			return 0;
		return result->second.get();
	}
	t_adventure_tile& get_adv_tile(t_level_map_point_2d const& point)
	{
		return m_tiles.get(point);
	}
	t_adventure_tile const& get_adv_tile(t_level_map_point_2d const& point) const
	{
		return m_tiles.get(point);
	}
	bool is_open(t_adv_map_point const& point, t_creature_array const& army) const // to the army
	{
		t_adventure_tile const& tile = get_adv_tile(point);

		return !tile.blocks_army(army, *this, point.on_bridge, k_path_search_5);
	}
	bool is_ocean(t_level_map_point_2d const& point) const
	{
		t_adventure_tile const& tile = get_adv_tile(point);

		return !tile.is_land();
	}
	int get_local_player_number() const
	{
		return m_local_player;
	}
	bool guards_can_move() const
	{
		return m_guards_can_move;
	}
	t_player* get_player(t_player_color color) const
	{
		int number = get_player_number(color);

		if (number < 0)
			return 0;
		return m_players[number].get();
	}
	t_player& get_player(int number) const
	{
		return *m_players[number];
	}
	int get_player_count() const
	{
		return m_players.size();
	}
	int          get_team_lighthouse_count(int player_number) const;
	t_difficulty get_difficulty() const
	{
		return m_difficulty;
	}

private:
	typedef std::map<unsigned int, t_counted_ptr<t_adventure_object> > t_global_id_map;

	struct t_object_node
	{
		t_object_node();
		~t_object_node();

		t_counted_ptr<t_adventure_object> object;
		int                               m_unknown_4;
		int                               m_unknown_8;
	};

	char                                  m_unknown_10[0x34];
	t_skill_set                           m_allowed_skills;
	char                                  m_unknown_4c[0xa0];
	int                                   m_day;
	t_default_hero_list                   m_default_heroes;
	char                                  m_unknown_120[0x140];
	t_global_id_map                       m_global_ids;
	bool                                  m_guards_can_move;
	char                                  m_unknown_271[7];
	int                                   m_local_player; // the player at this computer
	std::string                           m_loss_condition_strings[k_player_color_count];
	char                                  m_unknown_2dc[0x10];
	t_isometric_map<t_adventure_tile>     m_tiles;
	char                                  m_unknown_318[0x2e0];
	std::vector<t_object_node>            m_objects;
	char                                  m_unknown_608[0x34];
	std::vector<t_counted_ptr<t_player> > m_players;
	t_difficulty                          m_difficulty;
	char                                  m_unknown_650[0x364];
	bool                                  m_standard_victory_condition;
	char                                  m_unknown_9b5[0xdf];
	std::string                           m_victory_condition_strings[k_player_color_count];
};

#endif
