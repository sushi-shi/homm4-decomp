// The adventure map with everything on it, and the state of the game.
//
// Evidence: the debug map has the names of the functions.
//
// Evidence: this header reads hero.h and adv_obelisk.h, and not town.h: the numbers of the
// initializers in 43 units, and std::vector<bool> stands in front of the list of the events there.
#ifndef ADVENTURE_MAP_H
#define ADVENTURE_MAP_H

#include <assert.h>

#include <bitset>
#include <exception>
#include <list>
#include <map>
#include <streambuf>
#include <string>
#include <vector>

#include "abstract_adventure_map.h"
#include "adv_obelisk.h"
#include "adventure_events_playback.h"
#include "adventure_object_global_id.h"
#include "artifact_ai_importance_map.h"
#include "artifact_set.h"
#include "bool_array.h"
#include "calendar.h"
#include "campaign_file_ref.h"
#include "caravan_set.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "default_heroes.h"
#include "difficulty.h"
#include "hero.h"
#include "isometric_map.h"
#include "level_map_point_2d_list.h"
#include "map_size.h"
#include "minimum_maximum.h"
#include "obelisk_data.h"
#include "obelisk_marker.h"
#include "owned_ptr.h"
#include "path_search_type.h"
#include "respawn_point.h"
#include "saved_game_header.h"
#include "scenario_cut_scene_info.h"
#include "shroud_transition_map.h"
#include "skill_set.h"
#include "spell.h"
#include "spell_ai_importance_map.h"
#include "string_insensitive_compare.h"
#include "uncopyable.h"
#include "vector_set.h"
// Evidence: this one is behind shroud_transition_map.h, because the debug build has std::find() of
// remove_trigger behind the functions of that map.
#include "adventure_tile.h"

class t_actor;
class t_adv_ferry;
class t_adv_magi_eye;
class t_adv_obelisk;
class t_adv_shipyard;
class t_adv_subterranean_gate;
class t_adventure_event_base;
class t_caravan_cache_manager;
class t_player;
class t_carryover_data;
class t_network_player_map;
class t_saved_combat;
class t_adv_teleporter_exit;
class t_adv_whirlpool;
class t_adventure_object_cache_manager;
class t_gateway;
class t_global_continuous_event;
class t_global_placed_event;
class t_global_timed_event;
class t_global_triggerable_event;
class t_visibility_point;
class t_adventure_ai;
class t_adventure_frame;
class t_adventure_map_window;
class t_adventure_object;
class t_adventure_path;
class t_external_string;
class t_army;
class t_ownable_garrisonable_adv_object;
class t_hero;
class t_map_header;
class t_owned_adv_object;
class t_progress_handler;
class t_town;
struct t_map_rect_2d;
struct t_player_setup;

enum k_spell_effects_event_id;

extern t_external_string const k_text_password_incorrect;

// The number of a player in the list of the map, where there is none: the owner of what no player
// owns, or the next human player if there is no other. The name is ours. k_player_none is a color.
int const k_no_player_number = -1;

// The team of what no player owns, and that which wins or has all towns while none does. The name
// is ours.
int const k_no_team = -1;

// Which of the points increase_visibility() shows.
enum t_increase_visibility_type
{
	k_increase_visibility_all,  // land and water
	k_increase_visibility_land, // only the land
	k_increase_visibility_water // only the water
};

class t_adventure_map : public t_abstract_adventure_map, public t_counted_object, private t_uncopyable
{
	class t_town_list : public std::list<t_counted_ptr<t_town> >
	{
	}; // SIZE(t_town_list, 0xc)

public:
	// The player has been told already why the map cannot be read.
	class t_read_failure_no_message : public std::exception
	{
	}; // SIZE(t_read_failure_no_message, 0xc)

	t_adventure_map();
	t_adventure_map(int size, int level_count, int terrain_random_seed, t_difficulty difficulty, int turn_duration,
	                bool guards_can_move, long expansion);
	virtual ~t_adventure_map();

	virtual int                          compute_height(t_abstract_adv_object const& object, t_level_map_point_2d const& point) const;
	virtual int                          get_first_object_id() const;
	virtual int                          get_last_object_id() const;
	virtual int                          get_next_object_id(int object_id) const;
	virtual t_abstract_adv_object&       get_object(int object_id);
	virtual t_abstract_adv_object const& get_object(int object_id) const;
	virtual t_level_map_point_2d         get_object_pos(int object_id) const;
	virtual int                          get_prev_object_id(int object_id) const;
	virtual t_shroud_transition_map*     get_shroud_transition_map_ptr(int team);
	virtual t_shroud_transition_map const*                  get_shroud_transition_map_ptr(int team) const;
	virtual t_abstract_adventure_tile const&                get_tile(t_level_map_point_2d point) const;
	virtual t_abstract_adventure_tile&                      get_tile(t_level_map_point_2d point);
	virtual t_abstract_adventure_tile_vertex const&         get_tile_vertex(t_level_map_point_2d point) const;
	virtual t_abstract_adventure_tile_vertex&               get_tile_vertex(t_level_map_point_2d point);
	virtual t_quad<t_abstract_adventure_tile_vertex const&> get_tile_vertex_quad(t_level_map_point_2d point) const;
	virtual t_quad<t_abstract_adventure_tile_vertex&>       get_tile_vertex_quad(t_level_map_point_2d point);
	virtual bool                                            is_floating(int object_id) const;

	// The number of days since the start of the game.
	int get_day() const
	{
		return m_day;
	}
	unsigned int          get_event_tick() const; // counts the turns of the players
	void                  increment_event_tick();
	bool                  record_replay_shroud(t_memory_buffer& terrain, t_memory_buffer& shroud);
	bool                  use_replay_shroud(); // false if none was recorded
	void                  update_event_buffer();
	t_player const&       get_current_player() const;
	int                   get_current_player_number() const;
	t_player&             get_current_player();
	t_adventure_ai&       get_ai();
	t_adventure_ai const& get_ai() const;
	t_player&             get_local_player() const
	{
		return *m_players[m_local_player_number];
	}
	void                           add(t_army* army);
	void                           add(t_ownable_garrisonable_adv_object* garrison);
	void                           add(t_town* town);
	void                           attach(t_adventure_map_window* window); // NULL when it closes
	void                           clear_path();
	void                           clear_selection();
	t_counted_ptr<t_adventure_map> create_replay_map(t_progress_handler* handler);
	void                           display_selection(t_adventure_object* object);
	void                           display_path(t_adventure_path const& path, int movement); // that the army still has
	void                           add_defeated_hero(t_hero* hero);
	void                           add_free_materials(); // to the player at this computer
	void                           add_to_total_income(int amount); // in gold a day, of a town or a mine, whoever owns it
	void                           add_obelisk_marker(t_obelisk_color color, t_obelisk_marker const& marker)
	{
		m_obelisk_markers[color].push_back(marker);
	}
	void               add_player(t_counted_ptr<t_player> player);
	void               add_respawn_point(t_respawn_point const& point);
	void               cache_adventure_object_state(t_adventure_object* object);
	void               add_mapped_name(std::string const& name, t_hero* hero);
	void               add_mapped_name(std::string const& name, t_town* town);
	t_skill_set const& get_allowed_skills() const
	{
		return m_allowed_skills;
	}
	std::bitset<k_spell_count> const& get_allowed_spells() const
	{
		return m_allowed_spells;
	}
	t_caravan_set& get_caravans()
	{
		return m_caravans;
	}
	t_default_hero get_generic_hero(int portrait_id) const
	{
		return m_default_heroes.get_generic(portrait_id);
	}
	std::vector<t_default_hero> get_unused_heroes(t_hero_class hero_class, bool is_male) const
	{
		return m_default_heroes.get_unused(hero_class, is_male);
	}
	bool           is_hero_portrait_used(int portrait_id) const
	{
		return m_default_heroes.is_portrait_used(portrait_id);
	}
	void           record_hero_usage(int biography_id, int portrait_id)
	{
		m_default_heroes.use(biography_id, portrait_id);
	}
	void           free_hero_usage(int biography_id, int portrait_id)
	{
		m_default_heroes.discard(biography_id, portrait_id);
	}
	void                                  add_deletion_marker(std::string const& name, t_adv_map_point const& point);
	t_counted_ptr<t_carryover_data>       build_carry_out_data(); // stores it first if that has not happened
	t_counted_const_ptr<t_carryover_data> get_carry_in_data();
	// What is left of the data of the map before while the map is read, later the
	// data for the next map.
	t_carryover_data const*               get_carry_out_data() const;
	t_carryover_data*                     get_carry_out_data();
	int                                   get_new_single_use_id()
	{
		return m_next_single_use_id++;
	}
	int            get_or_add_player_number(t_player_color color);
	std::string    get_random_name(t_qualified_adv_object_type const& type); // for an object of the type
	int            get_victory_timer() const // in days
	{
		return m_victory_timer;
	}
	t_creature_type get_next_month_creature()
	{
		return m_next_month_creature;
	}
	// The same as get_expansion_version.
	//
	// Evidence: choose_next_month_creature calls the one and has a copy of the other; the
	// name of this one is ours.
	int            get_expansion() const
	{
		return m_expansion;
	}
	int                     get_expansion_version() const; // the t_expansion_version that the map needs
	int                     get_player_number(t_player_color color) const; // less than 0 if nobody plays the color
	bool                    get_boolean_script_variable(std::string const& name, bool& value) const;
	t_adventure_map_window* get_map_window() const;
	t_hero*                 get_mapped_hero(std::string const& name); // NULL if the map has no hero of this name
	t_hero const*           get_mapped_hero(std::string const& name) const;
	t_town*                 get_mapped_town(std::string const& name);
	t_town const*           get_mapped_town(std::string const& name) const;
	int                     get_next_human_player() const;
	bool                    get_numeric_script_variable(std::string const& name, int& value) const;
	void                    increment_spell_count(t_spell spell) // a mage guild, a shrine or a parchment got it
	{
		m_spell_counts[spell]++;
	}
	bool                          can_place_new_boat(t_adv_map_point const& point, bool ignore_objects) const;
	bool                          has_empty_boat(t_player const& player);
	bool                          is_game_over();
	bool                          is_hotseat() const; // several players at one computer
	bool                          is_multiplayer() const;
	bool                          is_network() const;
	void                          clear_saved_combat();
	t_counted_ptr<t_saved_combat> get_saved_combat()
	{
		return m_saved_combat;
	}
	void           post_trigger(t_army* army, t_adventure_object* object, t_adventure_frame* frame);
	void           process_continuous_events(t_adventure_frame* frame);
	void           process_timed_events(t_adventure_frame* frame);
	void           resume_turn(t_adventure_frame* frame); // after a combat
	void           process_triggerable_events(std::string const& name, t_adventure_frame* frame);
	void           process_placed_events(std::string const& name, t_army& army, t_counted_ptr<t_adventure_object> object);
	void           remove_by_deletion_marker(std::string const& name); // removes the objects with this marker
	void           set_boolean_script_variable(std::string const& name, bool value);
	void           attach_event_to_adventure_map(t_adventure_event_base* event);
	void           attach_event_to_adventure_map(t_adventure_object* object, t_adventure_event_base* event);
	bool           record_remove_event(t_adventure_object* object);
	bool           record_set_owner_event(t_owned_adv_object* object, int player_number);
	bool           record_set_owner_event(t_army* army, int player_number);
	bool           record_placement_event(t_adventure_object* object, t_level_map_point_2d position);
	bool           record_update_event(t_adventure_object* object, bool has_new_model);
	bool           record_update_event(t_caravan* caravan);
	void           rollback_replay_events(int player_number);
	bool           record_look_trigger_event(t_actor* actor, t_direction direction);
	bool           record_set_action_event(t_actor* actor, t_adv_actor_action_id action);
	bool           record_mover_event(t_army* army, t_adventure_path const& path, bool only_today, t_adv_map_point start);
	bool           record_teleport_event(t_adventure_object* object, t_adv_map_point from, t_level_map_point_2d to);
	void           decrement_victory_timer() // after the day of the last player, while a team has all towns
	{
		m_victory_timer--;
	}
	void set_is_replay_map(bool is_replay_map)
	{
		m_is_replay_map = is_replay_map;
	}
	void start_event_record();
	void stop_event_record();
	// Without a map of the players everybody keeps his number.
	bool read(std::streambuf& stream, t_progress_handler* handler, t_network_player_map const* players);
	bool read_replay_events(std::streambuf& stream);
	void write(std::streambuf& stream, t_progress_handler* handler, t_counted_ptr<t_saved_combat> combat);
	std::list<t_counted_ptr<t_adventure_event_base> > const& get_events_list();
	void                                                     set_event_header(t_saved_game_header const& header);
	t_level_map_point_2d                                     get_obelisk_artifact_position(t_obelisk_color color) const;
	void set_obelisk_artifact_position(t_obelisk_color color, t_level_map_point_2d const& position);
	void set_obelisk_completed(t_obelisk_color color, bool completed);
	void set_current_player(int number);
	void process_day_end(t_adventure_frame* frame);
	void set_next_player(t_adventure_frame* frame);
	void store_map_score(int score, int days);
	void update_shroud_transition_maps();
	void reset_danger() // the path finder has to look for the enemies again
	{
		m_danger_is_valid = false;
	}
	void set_game_over(bool is_game_over)
	{
		m_game_over = is_game_over;
	}
	void add_turn_time(int time)
	{
		m_turn_time += time;
	}
	unsigned long get_turn_time() const
	{
		return m_turn_time;
	}
	void set_turn_time(int time)
	{
		m_turn_time = time;
	}
	t_creature_type get_previous_month_creature() // the one that came with the present month
	{
		return m_previous_month_creature;
	}
	int get_winning_team() const
	{
		return m_winning_team;
	}
	void set_winning_team(int team) // or k_no_team
	{
		m_winning_team = team;
		m_victory_timer = 3;
	}
	int get_town_count() const
	{
		return m_towns.size();
	}
	int get_total_income() const
	{
		return m_total_income;
	}
	t_difficulty get_player_difficulty() const
	{
		return m_player_difficulty;
	}
	int get_map_number() const // in the campaign
	{
		return m_map_number;
	}
	int get_turn_duration_index() const // in milliseconds, in spite of the name; 0 without a limit
	{
		return m_turn_duration;
	}
	void set_day(int day)
	{
		m_day = day;
	}
	bool is_replay_map() const
	{
		return m_is_replay_map;
	}
	// map_number: which of the maps of the campaign it is.
	bool read_from_map(std::streambuf& stream, t_campaign_file_ref const& campaign, int map_number,
	                   bool is_multi_scenario, bool can_choose_position, t_progress_handler* handler, t_player_setup const* setups,
	                   t_difficulty difficulty, int turn_duration, t_counted_const_ptr<t_carryover_data> carryover_data,
	                   bool guards_can_move, bool is_password_protected);
	void add_magi_eye(t_adv_magi_eye& eye);
	void add_gateway(t_counted_ptr<t_gateway> const& gateway);
	void add_obelisk(t_adv_obelisk& obelisk);
	std::vector<t_adv_obelisk>                         get_obelisk_list(int color); // or k_all_obelisk_colors
	void                                               add_shipyard(t_adv_shipyard& shipyard);
	void                                               add_whirlpool(t_counted_ptr<t_adv_whirlpool> const& whirlpool);
	std::vector<t_counted_ptr<t_adv_whirlpool> >       get_whirlpools();
	std::vector<t_counted_const_ptr<t_adv_whirlpool> > get_whirlpools() const;
	void                                               remove_shipyard(t_adv_shipyard& shipyard);
	void                                               remove_whirlpool(t_counted_ptr<t_adv_whirlpool> const& whirlpool);

	bool                               get_obelisk_completed(t_obelisk_color color) const; // its puzzle
	std::list<t_obelisk_marker> const& get_obelisk_marker_list(t_obelisk_color color) const
	{
		return m_obelisk_markers[color];
	}
	std::vector<t_counted_ptr<t_obelisk_reward> > const& get_obelisk_reward_list(t_obelisk_color color) const
	{
		return m_obelisk_data[color].get_reward_list();
	}
	bool                              get_obelisk_treasure_placed(t_obelisk_color color) const;
	// How many of them a player must have seen before the treasure gets its place.
	int                               get_required_obelisks(t_obelisk_color color) const;
	void                              set_obelisk_treasure_placed(t_obelisk_color color, bool placed);

	void                                               add_teleporter_exit(t_counted_ptr<t_adv_teleporter_exit> const& exit);
	std::vector<t_counted_ptr<t_gateway> >             get_gateways(int type);
	std::vector<t_counted_const_ptr<t_gateway> >       get_gateways(int type) const;
	std::vector<t_counted_ptr<t_adv_teleporter_exit> > get_teleporter_exits(int type);
	std::vector<t_counted_const_ptr<t_adv_teleporter_exit> > get_teleporter_exits(int type) const;
	void                                                     remove_gateway(t_counted_ptr<t_gateway> const& gateway);
	void                              remove_teleporter_exit(t_counted_ptr<t_adv_teleporter_exit> const& exit);
	bool                              activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                                                   t_adventure_frame* frame);
	void                              assign_global_id(t_adventure_object* object, unsigned int const& global_id);
	t_adventure_object*               get_adventure_object_with_gid(unsigned int const& global_id);
	t_adventure_object_cache_manager* get_cache_manager();
	void                              memory_cache_refrence_remove(unsigned int global_id);
	t_hero*                           create_hero(t_default_hero const& default_hero, t_town_type alignment) const;
	unsigned int                      get_new_global_adventure_id()
	{
		return m_global_id_factory.get_new_id();
	}
	// The object that an army sets off when it comes to the point from the direction.
	t_adventure_object* get_trigger_object(t_adv_map_point const& point, t_direction direction, t_creature_array const* army) const;
	t_adventure_object* get_trigger_object(t_adv_map_point const& point, t_creature_array const* army) const;
	// The points whose visibility changes come into the set. In the attack range the army sees one
	// level of stealth more.
	void increase_visibility(int team, t_level_map_point_2d const& point, t_map_point_2d const& size, int scouting_range,
	                         int attack_range, t_skill_mastery anti_stealth, t_vector_set<t_visibility_point>& changes);
	void increase_visibility(int team, t_level_map_point_2d const& point, t_map_point_2d const& size, int scouting_range,
	                         t_tile_visibility visibility, t_vector_set<t_visibility_point>& changes,
	                         t_increase_visibility_type type);
	void increase_visibility(int team, t_level_map_point_2d const& point, t_map_point_2d const& size, int scouting_range,
	                         int attack_range, t_tile_visibility visibility, t_skill_mastery anti_stealth,
	                         t_vector_set<t_visibility_point>& changes, t_increase_visibility_type type);
	bool record_adv_spell_effect(t_army* army, k_spell_effects_event_id effect, bool run_modal);
	// The army has set off an object that shows a part of the map.
	bool record_visiblity_event(t_army* army, t_adv_map_point const& point, t_direction direction, t_adventure_object* object);
	bool is_ramp_open(t_adv_map_point const& point, t_direction direction) const;
	void on_visibility_changed(int team, int level, t_vector_set<t_visibility_point>& changes);
	void remove_visibility(int team, t_level_map_point_2d const& point, t_map_point_2d const& size, int scouting_range,
	                       t_vector_set<t_visibility_point>& changes);
	void remove_object(t_adventure_object* object);
	void remove_object(unsigned int const& global_id);
	void remove(t_army* army);
	void remove(t_ownable_garrisonable_adv_object* garrison);
	// How much the computer players want an artifact, with the spell of a parchment or a scroll.
	t_ai_importance get_ai_importance_for_artifact(t_artifact const& artifact) const;
	t_ai_importance get_ai_importance_for_artifact(t_artifact_type type, t_spell spell) const;
	void            remove(t_town* town);
	void            add_caravan(t_counted_ptr<t_caravan> caravan);
	void            remove_caravan(t_counted_ptr<t_caravan> caravan);
	// The record of the events, for a player who sees the turns of the others again.
	void                       attach_event_to_state_cache(t_adventure_object* object, t_adventure_event_base* event);
	t_saved_game_header const& get_event_header();
	bool                       read_and_place_adventure_object(std::streambuf& stream, t_saved_game_header const& header,
	                                                           t_counted_ptr<t_adventure_object>& object);
	bool                       write_adventure_object(std::streambuf& stream, t_saved_game_header const& header,
	                                                  t_adventure_object* object) const;
	void                       add_subterranean_gate(t_counted_ptr<t_adv_subterranean_gate> gate);
	std::vector<t_counted_ptr<t_adv_subterranean_gate> > const& get_subterranean_gates();
	void                                           remove_subterranean_gate(t_counted_ptr<t_adv_subterranean_gate> const& gate);
	void                                           add_ferry(t_counted_const_ptr<t_adv_ferry> const& ferry);
	std::vector<t_counted_const_ptr<t_adv_ferry> > get_ferries() const;
	// The ferries between which an army can travel.
	std::vector<t_counted_const_ptr<t_adv_ferry> > get_ferries_in_group(t_counted_const_ptr<t_adv_ferry> ferry) const;
	void                                           remove_ferry(t_counted_const_ptr<t_adv_ferry> const& ferry);
	// The ones that were given out least so far.
	std::bitset<k_spell_count> select_spells(std::bitset<k_spell_count> const& spells) const;
	void                       set_loss_condition_string(t_player_color color, std::string const& text)
	{
		assert((color > k_player_none) && (color < k_player_gray));
		m_loss_condition_strings[color] = text;
	}
	void            set_numeric_script_variable(std::string const& name, int value);
	void            set_standard_victory_condition(bool is_standard)
	{
		m_standard_victory_condition = is_standard;
	}
	void            set_victory_condition_string(t_player_color color, std::string const& text)
	{
		m_victory_condition_strings[color] = text;
	}

	t_adventure_object const& get_adv_object(int number) const
	{
		return *m_objects[number].object;
	}
	t_adventure_object& get_adv_object(int number)
	{
		return *m_objects[number].object;
	}
	// Dead in retail (never called).
	//
	// Evidence: adv_subterranean_gate of the debug build has the constructor of a const_iterator of
	// this map from a node among what a function that is no template asks for.
	t_adventure_object const* get_object_by_global_id(unsigned int id) const
	{
		if (id == k_no_global_id)
			return NULL;

		t_global_id_map::const_iterator result = m_global_ids.find(id);

		if (result == m_global_ids.end())
			return NULL;
		return result->second;
	}
	t_adventure_object* get_object_by_global_id(unsigned int id)
	{
		if (id == k_no_global_id)
			return NULL;

		t_global_id_map::iterator result = m_global_ids.find(id);

		if (result == m_global_ids.end())
			return NULL;
		return result->second;
	}
	unsigned long get_new_caravan_id()
	{
		return m_next_caravan_id++;
	}
	t_adventure_tile& get_adv_tile(t_level_map_point_2d const& point)
	{
		return m_tiles.get(point);
	}
	t_adventure_tile const& get_adv_tile(t_level_map_point_2d const& point) const
	{
		return m_tiles.get(point);
	}
	t_adventure_tile const& operator[](t_level_map_point_2d point) const
	{
		return m_tiles.get(point);
	}
	bool is_blocked(t_adv_map_point const& point) const
	{
		return m_tiles.get(point).is_blocked(point.on_bridge);
	}
	bool is_blocked(t_adv_map_point const& point, t_direction direction) const;
	bool is_permanently_blocked(t_adv_map_point const& point) const;
	// Whether something at the two cells beside a diagonal step stands in its way.
	bool corners_block(t_adv_map_point const& from, t_adv_map_point const& to, t_direction direction) const;
	bool is_trigger(t_adv_map_point point)
	{
		return get_adv_tile(point).is_trigger(point.on_bridge);
	}
	bool is_open(t_adv_map_point const& point, t_creature_array const& army) const // to the army
	{
		t_adventure_tile const& tile = get_adv_tile(point);

		return !tile.blocks_army(army, *this, point.on_bridge, k_path_search_open);
	}
	bool is_land(t_level_map_point_2d const& point) const
	{
		return get_adv_tile(point).is_land();
	}
	// Dead in retail (never called).
	bool is_river(t_level_map_point_2d const& point) const
	{
		return get_adv_tile(point).is_river();
	}
	// Evidence: in the debug build it was !is_land(point). With this body all callers give the code
	// of the game; with a named tile four of them do not.
	bool is_ocean(t_level_map_point_2d const& point) const
	{
		return m_tiles.get(point).is_ocean();
	}
	bool is_cheater() const
	{
		return m_cheater;
	}
	void set_cheater(bool is_cheater)
	{
		m_cheater = is_cheater;
	}
	void set_local_player(int number)
	{
		m_local_player_number = number;
	}
	void set_player_difficulty(t_difficulty difficulty)
	{
		if (difficulty < k_difficulty_novice)
			difficulty = k_difficulty_novice;
		else if (difficulty > k_difficulty_champion)
			difficulty = k_difficulty_champion;
		m_player_difficulty = difficulty;
	}
	t_campaign_file_ref const& get_file_ref() const
	{
		return m_file_ref;
	}
	t_artifact_set const& get_allowed_artifacts() const
	{
		return m_allowed_artifacts;
	}
	t_artifact_type get_random_artifact(t_artifact_level level);
	t_artifact_type get_random_potion();
	t_spell         get_random_parchment(int level); // the spell of a parchment or a scroll
	void            reuse(t_artifact_type artifact); // it can be found again
	void            use_artifact(t_artifact_type artifact)
	{
		m_used_artifacts.set(artifact);
	}
	t_artifact_type get_random_artifact(t_artifact_type const* artifacts, int artifact_count);
	int             get_local_player_number() const
	{
		return m_local_player_number;
	}
	bool get_standard_victory_condition() const // the last team wins
	{
		return m_standard_victory_condition;
	}
	bool can_choose_position() const // of the campaign: whether the player chose the color
	{
		return m_can_choose_position;
	}
	t_artifact_set const& get_carry_in_artifacts() const
	{
		return m_carry_in_artifacts;
	}
	t_map_size get_map_size_type() const
	{
		int size = get_size();

		if (size <= k_small_map_size)
			return k_map_size_small;
		if (size <= k_medium_map_size)
			return k_map_size_medium;
		if (size <= k_large_map_size)
			return k_map_size_large;
		return k_map_size_extra_large;
	}
	bool is_multi_scenario() const // part of a campaign
	{
		return m_multi_scenario;
	}
	bool is_password_protected() const;
	bool guards_can_move() const
	{
		return m_guards_can_move;
	}
	std::string const& get_loss_condition_string(t_player_color color) const
	{
		assert((color > k_player_none) && (color < k_player_gray));
		return m_loss_condition_strings[color];
	}
	std::string const& get_victory_condition_string(t_player_color color) const
	{
		assert((color > k_player_none) && (color < k_player_gray));
		return m_victory_condition_strings[color];
	}
	t_player* get_player(t_player_color color) const
	{
		int number = get_player_number(color);

		if (number < 0)
			return NULL;
		return m_players[number].get();
	}
	t_player& get_player(int id) const
	{
		assert(id < m_players.size());
		return *m_players[id];
	}
	std::vector<t_counted_ptr<t_player> > const& get_players() const
	{
		return m_players;
	}
	int get_player_count() const
	{
		return m_players.size();
	}
	float get_percent_explored(int team) const; // 1 for all of the map
	int   get_team_lighthouse_count(int player_number) const;
	void  initialize_players(t_difficulty difficulty);
	bool  has_human_players(int team) const;
	// -1 if there is none, or if only computer players of the team have towns. Towns
	// without an owner do not count.
	int   which_team_owns_all_towns() const;
	int   get_saved_game_version() const
	{
		return m_saved_game_version;
	}
	std::vector<t_adv_magi_eye> const& get_magi_eyes() const
	{
		return m_magi_eyes;
	}
	std::list<t_counted_ptr<t_army> >::iterator get_armies_begin()
	{
		return m_armies.begin();
	}
	std::list<t_counted_ptr<t_army> >::iterator get_armies_end()
	{
		return m_armies.end();
	}
	std::list<t_counted_ptr<t_ownable_garrisonable_adv_object> >::iterator get_garrisons_begin()
	{
		return m_garrisons.begin();
	}
	std::list<t_counted_ptr<t_ownable_garrisonable_adv_object> >::iterator get_garrisons_end()
	{
		return m_garrisons.end();
	}
	std::list<t_counted_ptr<t_adv_shipyard> >&  get_shipyards();
	std::list<t_counted_ptr<t_town> >::iterator get_towns_begin()
	{
		return m_towns.begin();
	}
	std::list<t_counted_ptr<t_town> >::const_iterator get_towns_begin() const
	{
		return m_towns.begin();
	}
	std::list<t_counted_ptr<t_town> >::iterator get_towns_end()
	{
		return m_towns.end();
	}
	std::list<t_counted_ptr<t_town> >::const_iterator get_towns_end() const
	{
		return m_towns.end();
	}

protected:
	bool check_player_passwords(t_network_player_map const* players); // throws if one of them gives up
	void choose_next_month_creature();
	void create_shroud_transition_maps();
	bool read_shroud_transition_maps(std::streambuf& stream, int version);
	void rebuild_shroud_transitions(); // creates the maps too
	void rebuild_shroud_transitions(int team);
	bool write_shroud_transition_maps(std::streambuf& stream) const;
	void do_new_month();
	void float_object(int object_id)
	{
		on_floating_object(object_id);
	}
	void sink_object(int object_id)
	{
		on_object_sunk(object_id);
	}
	void calculate_ferry_groups() const; // again, after a ferry has been added or removed
	void calculate_ferry_groups_add_ferry(t_adv_ferry const* ferry, t_level_map_point_2d_list& points, t_bool_array& tested,
	                                      int group_number, std::vector<t_counted_const_ptr<t_adv_ferry> >& group,
	                                      std::map<t_adv_ferry const*, t_level_map_point_2d_list> const& ferry_points) const;
	void initialize();
	void initialize(int size, int level_count, int terrain_random_seed, t_difficulty difficulty, int turn_duration,
	                long expansion);
	void process_new_day();
	void begin_neutral_turn(); // of the objects that have no owner
	int  get_next_player() const;
	int  get_next_player(int number) const; // after this one
	bool read_deletion_marker_map(std::streambuf& stream, int version);
	bool read_events(std::streambuf& stream, int version);
	bool read_obelisk_data(std::streambuf& stream, int version);
	bool read_script_variable_maps(std::streambuf& stream, int version);
	void send_event(t_adventure_event_base* event);
	bool write_deletion_marker_map(std::streambuf& stream) const;
	bool write_events(std::streambuf& stream) const;
	bool write_obelisk_data(std::streambuf& stream) const;
	bool write_script_variable_maps(std::streambuf& stream) const;
	bool read_allowed_heroes(std::streambuf& stream, int version);
	bool read_allowed_spells(std::streambuf& stream, int version);
	bool read_caravans(std::streambuf& stream, int version);
	bool read_carryover_data(std::streambuf& stream, int version);
	bool read_defeated_heroes(std::streambuf& stream, int version);
	bool read_replay_events(std::streambuf& stream, int version);
	bool read_terrain_map(std::streambuf& stream, int version);
	bool read_winloss_strings(std::streambuf& stream, int version);
	bool write_allowed_spells(std::streambuf& stream) const;
	bool read_ai_importance_maps(std::streambuf& stream, int version);
	bool read_allowed_artifacts(std::streambuf& stream, int version);
	bool read_allowed_skills(std::streambuf& stream, int version);
	bool read_carryover_artifacts(std::streambuf& stream, int version);
	bool read_cut_scene_info(std::streambuf& stream, int version);
	bool read_monthly_creatures(std::streambuf& stream, int version);
	bool read_replay_event_state_cache(std::streambuf& stream);
	bool write_ai_importance_maps(std::streambuf& stream) const;
	bool write_allowed_artifacts(std::streambuf& stream) const;
	bool write_allowed_heroes(std::streambuf& stream) const;
	bool write_allowed_skills(std::streambuf& stream) const;
	bool write_carryover_artifacts(std::streambuf& stream) const;
	bool write_carryover_data(std::streambuf& stream) const;
	bool write_cut_scene_info(std::streambuf& stream) const;
	bool write_defeated_heroes(std::streambuf& stream) const;
	bool write_replay_event_state_cache(std::streambuf& stream) const;
	bool write_winloss_strings(std::streambuf& stream) const;
	void calculate_ferry_groups_push(t_level_map_point_2d const& point, t_level_map_point_2d_list& points,
	                                 t_bool_array& tested) const;
	bool write_caravans(std::streambuf& stream) const;
	bool write_monthly_creatures(std::streambuf& stream) const;
	bool write_replay_events(std::streambuf& stream) const;
	bool write_terrain_map(std::streambuf& stream) const;
	bool read_ai_importance_maps_from_map(std::streambuf& stream, t_map_header const& header);
	bool read_allowed_artifacts_from_map(std::streambuf& stream, t_map_header const& header);
	bool read_allowed_heroes_from_map(std::streambuf& stream, t_map_header const& header);
	bool read_allowed_skills_from_map(std::streambuf& stream, t_map_header const& header);
	bool read_allowed_spells_from_map(std::streambuf& stream, t_map_header const& header);
	bool read_carryover_artifacts_from_map(std::streambuf& stream, t_map_header const& header);
	bool read_continuous_events_from_map(std::streambuf& stream, t_map_header const& header);
	bool read_cut_scene_info_from_map(std::streambuf& stream, t_map_header const& header);
	bool read_obelisk_data_from_map(std::streambuf& stream, t_map_header const& header);
	void read_heights(std::streambuf& stream, t_progress_handler* handler);
	bool read_placed_events_from_map(std::streambuf& stream, t_map_header const& header);
	bool read_player_data_body_from_map(std::streambuf& stream, t_map_header const& header);
	bool read_timed_events_from_map(std::streambuf& stream, t_map_header const& header);
	bool read_triggerable_events_from_map(std::streambuf& stream, t_map_header const& header);
	void read_tile(std::streambuf& stream, t_adventure_tile& tile, t_level_map_point_2d const& point,
	               t_map_header const& header);
	void mark_danger(); // for the selected army
	bool set_players(t_map_header const& header, t_player_setup const* setups);
	virtual void stamp_object(int object_id);
	void         stamp_object_height(t_adventure_object const& object);
	void         store_carry_out_data();
	virtual void unstamp_object(int object_id);

	friend class t_adventure_object;

	int place_object(t_adventure_object* object, t_adv_map_point point); // returns its number

private:
	typedef std::map<t_counted_const_ptr<t_adv_ferry>, int>         t_ferry_group_map;
	typedef std::vector<t_counted_const_ptr<t_adv_ferry> >          t_ferry_group;
	typedef std::map<unsigned int, t_counted_ptr<t_adventure_object> > t_global_id_map;
	typedef std::map<std::string, bool, t_string_insensitive_less> t_boolean_variable_map;
	typedef std::map<std::string, std::list<t_adv_map_point>, t_string_insensitive_less> t_deletion_marker_map;
	typedef std::map<std::string, t_hero*, t_string_insensitive_less> t_mapped_hero_map;
	typedef std::map<std::string, t_town*, t_string_insensitive_less> t_mapped_town_map;
	typedef std::map<std::string, int, t_string_insensitive_less> t_numeric_variable_map;
	typedef std::vector<t_counted_ptr<t_global_continuous_event> >  t_continuous_event_vector;
	typedef std::vector<t_counted_ptr<t_global_placed_event> >      t_placed_event_vector;
	typedef std::vector<t_counted_ptr<t_global_timed_event> >       t_timed_event_vector;
	typedef std::vector<t_counted_ptr<t_global_triggerable_event> > t_triggerable_event_vector;

	struct t_object_node
	{
		t_counted_ptr<t_adventure_object> object;
		int                               next; // of a free node: the next free one
		int                               previous;
	}; // SIZE(t_object_node, 0xc)

	t_owned_ptr<t_adventure_ai>           m_ai;
	t_artifact_set                        m_allowed_artifacts;
	t_bool_array                          m_allowed_heroes; // by portrait
	t_skill_set                           m_allowed_skills;
	std::bitset<k_spell_count>            m_allowed_spells;
	std::list<t_counted_ptr<t_army> >     m_armies;
	// How much the computer players want an artifact, from the campaign editor. The game reads and
	// saves the three tables and does not use them.
	//
	// Evidence: the editor of Complete fills them on one page,
	// t_artifact_ai_importance_page; the second belongs to artifact 0x7c, the parchment
	// (0x004eac96), the third to 0xa6, the scroll (0x004eaef2).
	t_artifact_ai_importance_map                      m_artifact_importance;
	t_caravan_set                                     m_caravans;
	t_artifact_set                                    m_carry_in_artifacts; // that the heroes of the map before may keep
	t_artifact_set                                    m_carry_out_artifacts;
	t_counted_const_ptr<t_carryover_data>             m_carry_in_data;  // as it came from the map before
	t_counted_ptr<t_carryover_data>                   m_carry_out_data; // what is left of it, and at the end what goes on
	bool                                              m_carry_out_data_stored;
	std::bitset<k_obelisk_color_count>                m_obelisk_completed; // the puzzles
	bool                                              m_cheater;
	int                                               m_current_player_number;
	bool                                              m_danger_is_valid;
	int                                               m_day;
	mutable t_default_hero_list                       m_default_heroes;
	std::vector<t_counted_ptr<t_hero> >               m_defeated_heroes; // keeps them alive for m_mapped_heroes
	t_scenario_cut_scene_info                         m_epilogue;
	std::list<t_counted_ptr<t_adventure_event_base> > m_event_buffer;
	t_saved_game_header                               m_event_header;
	unsigned int                                      m_event_tick;
	int                                               m_expansion; // the t_expansion_version that the map needs
	t_campaign_file_ref                               m_file_ref;
	int                                               m_first_free_node; // of the objects
	int                                               m_first_object_id;
	mutable t_ferry_group_map                         m_ferry_group_numbers;
	mutable std::vector<t_ferry_group>                m_ferry_groups; // the ferries between which an army can travel
	mutable bool                                      m_ferry_groups_valid;
	bool                                              m_game_over;
	std::list<t_counted_ptr<t_ownable_garrisonable_adv_object> > m_garrisons;
	std::vector<std::vector<t_counted_ptr<t_gateway> > >         m_gateways; // by type
	t_adventure_global_id_factory                                m_global_id_factory;
	t_global_id_map                                              m_global_ids;
	bool                                                         m_guards_can_move;
	bool                                                         m_is_neutral_turn;
	bool                                                         m_is_processing_new_day;
	bool                                                         m_is_replay_map;
	int                                                          m_last_object_id;
	int                                                          m_local_player_number; // the player at this computer
	std::string                                                  m_loss_condition_strings[k_max_players];
	std::vector<t_adv_magi_eye>                                  m_magi_eyes;
	t_isometric_map<t_adventure_tile>                            m_tiles;
	t_boolean_variable_map                                       m_boolean_script_variables;
	t_deletion_marker_map                                        m_deletion_markers;
	t_mapped_hero_map                                            m_mapped_heroes; // by the names that the map gives them
	std::string                                                  m_map_loss_condition;
	int                                                          m_map_number; // in the campaign
	t_numeric_variable_map                                       m_numeric_script_variables;
	int                                                          m_terrain_random_seed;
	t_mapped_town_map                                            m_mapped_towns;
	t_adventure_map_window*                                      m_map_window; // NULL while nobody sees the map
	std::string                                                  m_map_victory_condition;
	int                                             m_saved_game_version; // of the file that the map comes from; -1 for none
	bool                                            m_can_choose_position;
	bool                                            m_multi_scenario;
	unsigned long                                   m_next_caravan_id;
	t_creature_type                                 m_next_month_creature; // the wandering armies of the next month
	std::vector<t_adv_obelisk>                      m_obelisks;
	t_level_map_point_2d                            m_obelisk_artifact_positions[k_obelisk_color_count];
	int                                             m_obelisk_counts[k_obelisk_color_count]; // on the map
	t_obelisk_data                                  m_obelisk_data[k_obelisk_color_count];
	std::list<t_obelisk_marker>                     m_obelisk_markers[k_obelisk_color_count];
	std::bitset<k_obelisk_color_count>              m_obelisk_treasures_placed;
	std::vector<t_object_node>                      m_objects;
	t_spell_ai_importance_map                       m_parchment_importance; // by the spell on it
	bool                                            m_password_protected;
	std::vector<t_counted_ptr<t_adventure_object> > m_path_arrows; // of the path that is shown
	t_placed_event_vector                           m_placed_events;
	std::vector<t_counted_ptr<t_player> >           m_players;
	t_difficulty                                    m_player_difficulty;
	t_creature_type                                 m_previous_month_creature; // the wandering armies of this month
	t_scenario_cut_scene_info                       m_prologue;
	bool                                            m_recording_events;
	t_counted_ptr<t_caravan_cache_manager>          m_replay_caravan_caches;
	t_counted_ptr<t_adventure_object_cache_manager> m_replay_object_caches;
	std::list<t_respawn_point>                      m_respawn_points;
	t_counted_ptr<t_saved_combat>                   m_saved_combat;
	t_counted_ptr<t_adventure_object>               m_selection_marker;
	std::list<t_counted_ptr<t_adv_shipyard> >       m_shipyards;
	t_owned_ptr<t_shroud_transition_map>            m_shroud_transition_maps[k_max_players]; // by team; NULL for the computer's
	int                                             m_next_single_use_id;
	t_spell_ai_importance_map                       m_scroll_importance; // by the spell on it
	int  m_spell_counts[k_spell_count]; // how often a mage guild, a shrine or a parchment got it
	bool m_standard_victory_condition;
	std::vector<t_counted_ptr<t_adv_subterranean_gate> >             m_subterranean_gates;
	std::vector<std::vector<t_counted_ptr<t_adv_teleporter_exit> > > m_teleporter_exits; // by type
	t_timed_event_vector                                             m_timed_events;
	int                        m_total_income; // in gold a day, of all towns and mines on the map, whoever owns them
	t_town_list                m_towns;
	unsigned long              m_turn_duration;
	unsigned long              m_turn_time; // what the player has used of it
	t_triggerable_event_vector m_triggerable_events;
	t_continuous_event_vector  m_continuous_events;
	t_artifact_set             m_used_artifacts; // they are not found again before all others were
	std::bitset<k_spell_count> m_used_parchments; // Dead in retail (never used)
	std::vector<t_bool_array>  m_used_names; // of the lists in random_names
	t_isometric_vertex_map<t_adventure_tile_vertex> m_vertices;
	std::string                                     m_victory_condition_strings[k_max_players];
	int m_victory_timer; // days until the team that has all towns wins
	std::vector<t_counted_ptr<t_adv_whirlpool> > m_whirlpools;
	int                                          m_winning_team; // or k_no_team
}; // SIZE(t_adventure_map, 0xb0c)

inline int t_adventure_map::get_required_obelisks(t_obelisk_color color) const
{
	return minimum(m_obelisk_counts[color], static_cast<int>(m_obelisk_data[color].get_needed_count()));
}

// The cells that may be within the scouting range of the center, which is in halves of a cell,
// inside a map of map_size.
t_map_rect_2d get_visibility_rect(t_map_point_2d const& center, int scouting_range, int map_size);

#endif
