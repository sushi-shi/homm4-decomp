// The place where a combat happens, with everything that stands on it.
//
// Evidence: partial, only what other units ask for. t_creature_stack gets the flag 0x36c as the argument `at_sea`,
// check_steal_enchantment (0x005B26C0) walks over the list 0xd0, get_attack_time (0x0050E640) runs on 0xe8.
// The constructor 0x005EB4A0 of t_combat_creature gives the numbers 0x384 to get_magic_resistance.
// t_battlefield_window reads 0x50 (get_base_height, by its place in the constructor of the debug build), 0x68, 0x350 and
// 0x524, and walks over the list 0x448.
#ifndef BATTLEFIELD_H
#define BATTLEFIELD_H

#include <list>
#include <streambuf>
#include <string>

#include "ai_combat_data_cache.h"
#include "battlefield_cell.h"
#include "battlefield_size.h"
#include "combat_action_message.h"
#include "combat_actor_action.h"
#include "combat_creature_list.h"
#include "combat_cursor_mode.h"
#include "combat_object_list.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "creature_type.h"
#include "combat_random_number_generator.h"
#include "creature_type.h"
#include "difficulty.h"
#include "direction.h"
#include "handler.h"
#include "idle_processor.h"
#include "isometric_map.h"
#include "map_rect_2d.h"
#include "missile_type.h"
#include "owned_ptr.h"
#include "player_color.h"
#include "spell.h"
#include "town_image_level.h"

class t_abstract_combat_object;
class t_abstract_grail_data_source;
class t_attack_angle_list;
class t_attackable_object;
class t_attackable_obstacle;
class t_battlefield_window;
class t_castle_gate;
class t_combat_action_message;
class t_combat_actor;
class t_combat_context;
class t_combat_creature;
class t_combat_footprint;
class t_combat_object_base;
class t_combat_spell;
class t_combat_window;
class t_creature_array;
class t_hero;
class t_mouse_window;
class t_player;
class t_stationary_combat_object;
class t_window;

struct t_attack_angle;
struct t_combat_escape_data;
struct t_map_point_2d;
struct t_map_point_3d;
struct t_pixel_24;
struct t_screen_point;
struct t_skill;

// The little picture beside a text that rises from a creature.
//
// Evidence: only the type has a known name. resolve_damage (0x005EF290) shows 8 with the damage that the armor keeps off,
// kill_permanently (0x005F3D20) shows 1, resurrect (0x005F38F0) 2 and show_angels (0x005F4D60) 4.
enum t_message_icon
{
	k_message_icon_none           = -1,
	k_message_icon_killed         = 1,
	k_message_icon_resurrected    = 2,
	k_message_icon_guardian_angel = 4,
	k_message_icon_spell_points   = 5,
	k_message_icon_absorbed       = 8
};

enum t_wall_bonus
{
	k_wall_bonus_none,
	k_wall_bonus_attacker, // it stands on the wall
	k_wall_bonus_defender  // the wall stands between them
};

// What a missile meets on its way to a target. Only the numbers are known, the names are guesses.
enum t_ranged_result
{
	k_ranged_result_clear,
	k_ranged_result_behind_wall,
	k_ranged_result_blocked
};

// Evidence: the names of the values are guesses, their use is not: 1 is set for a creature that acts by itself, 2 is asked for
// before a player's action goes to the other computer, 5 is set when an action begins.
enum t_combat_state
{
	k_combat_state_automatic_turn = 1,
	k_combat_state_player_turn = 2,
	k_combat_state_action = 5,
	k_combat_state_ended = 6 // the name is a guess
};

typedef std::list<t_counted_ptr<t_stationary_combat_object> > t_stationary_combat_object_list;

class t_battlefield : public t_counted_object, public t_idle_processor
{
public:
	class t_missile_strike_data
	{
	public:
		t_missile_strike_data(bool is_physical_attack, t_combat_action_message const& message);

		bool                           get_is_physical_attack() const;
		t_combat_action_message const& get_message() const;

	private:
		bool                    m_is_physical_attack;
		t_combat_action_message m_message;
	};

	t_battlefield(t_creature_array* attacker, t_creature_array* defender, t_combat_escape_data const& escape_data, int seed);
	virtual ~t_battlefield();

	virtual void on_idle();

	static void                         adjust_for_charging_bonus(int& damage, int distance)
	{
		if (distance > 500)
			damage = damage * (distance * 10 / 350 + 85) / 100;
	}

	void                                add(t_combat_creature* creature);
	void                                add_prompt(t_combat_creature& creature, std::string const& text);
	void                                begin_action(bool);
	bool                                begin_move(t_map_point_2d const& position); // of the creature that has to act
	void                                begin_ranged_attack(t_combat_creature* target);
	void                                begin_ranged_attack(t_map_point_2d const& target);
	void                                begin_spell(t_combat_creature const* target);
	void                                begin_spell(t_combat_creature const* target, t_handler_1<t_combat_creature&> handler,
	                                                t_handler_1<t_combat_creature&> end_handler, t_combat_action_message const& message);
	void                                begin_spell(t_map_point_2d const& target);
	// Returns false if the target has resisted.
	bool                                cast_spell(t_combat_creature const& caster, t_combat_creature& target, t_spell spell,
	                                               t_combat_action_message const& message, int power);
	void                                check_ranged_retaliation(t_combat_creature* attacker, t_combat_creature* target);
	bool                                check_resistance(t_combat_creature const& caster, t_combat_creature& target, t_spell spell);
	t_combat_creature*                  creature_hit_test(t_screen_point const& point) const;
	bool                                cell_hit_test(t_screen_point const& point, t_map_point_2d& cell) const;
	t_map_point_3d                      compute_label_position(t_abstract_combat_object const* label, t_map_point_3d const& position) const;
	int                                 compute_terrain_height_under_object(t_abstract_combat_object const& object,
	                                                                        t_map_point_2d const& position) const;
	t_combat_creature*                  find_summoned_creature(t_spell spell, t_creature_type type, bool defender);
	t_mouse_window*                     get_blocked_cursor() const;
	t_combat_creature_list              get_creatures_with_casualties(t_screen_point const& point, bool, bool) const;
	t_combat_creature_list              get_resurrection_targets(t_screen_point const& point, bool defender, t_spell spell) const;
	bool                                object_hit_test(t_abstract_combat_object const& object, unsigned long time,
	                                                    t_screen_point const& point) const;
	t_mouse_window*                     get_spell_cannot_cast_cursor() const;
	t_mouse_window*                     get_spell_cursor() const;
	void                                select_target(t_combat_creature* target);
	void                                add_action(t_handler action, bool unknown);
	void                                add_damage_text(t_combat_creature const& creature, int damage, int losses);
	void                                add_text(t_abstract_combat_object& object, std::string const& text, t_pixel_24 const& color,
	                                             t_message_icon icon);
	void                                add_threat(t_combat_creature* creature);
	void                                add_viewer(t_battlefield_window* window)
	{
		m_window = window;
	}
	void                                add_creature_label(t_abstract_combat_object* label);
	int                                 calculate_surrender_cost(bool defender) const;
	// Whether the heroes of a side are so much better in diplomacy that the other one has to accept. The name is a guess.
	bool                                can_force_surrender(bool defender, t_hero*& hero, t_skill& skill) const;
	bool                                can_place(t_combat_object_base const& object, t_map_point_2d const& position) const;
	bool                                can_retreat(bool defender, std::string* reason) const;
	bool                                can_see(t_combat_creature const& creature, t_combat_creature const& target) const;
	bool                                can_see_cell(t_combat_creature const& creature, t_map_point_2d const& position) const;
	bool                                can_see_cell(t_combat_creature const& creature, t_map_point_2d const& position,
	                                                 t_ranged_result& result) const;
	bool                                can_shoot(t_combat_creature const& creature) const;
	bool                                can_surrender(bool defender, std::string* reason) const;
	t_combat_creature_list::iterator    creatures_begin()
	{
		return m_creatures.begin();
	}
	t_combat_creature_list::iterator    creatures_end()
	{
		return m_creatures.end();
	}
	void                                end_animation(t_combat_creature& creature);
	void                                added(t_attackable_obstacle* obstacle);
	int                                 compute_terrain_height(t_map_point_2d const& position) const; // in parts of a cell
	int                                 compute_terrain_height(t_map_point_2d const& position, t_map_point_2d const& size) const;
	// The gate, the towers and the walls.
	t_stationary_combat_object_list::iterator castle_begin()
	{
		return m_stationary_objects.begin();
	}
	t_stationary_combat_object_list::iterator castle_end()
	{
		return m_stationary_objects.end();
	}
	// What the wall does between two points in parts of a cell.
	t_wall_bonus                        crosses_wall(t_map_point_2d const& start, t_map_point_2d const& end) const;
	void                                defend(); // ends the turn of the creature
	bool                                gate_is_blocked() const; // by a creature that stands in it
	bool                                gate_is_open() const;
	t_combat_creature*                  get_acting_creature() const;
	bool                                get_acting_side() const; // true for the defender
	void                                get_attack_angles(t_combat_creature const& creature, t_attackable_object const& target,
	                                                      t_attack_angle_list& result) const;
	t_combat_creature_list              get_area_targets(t_map_point_2d const& point, int radius, bool is_fire) const;
	t_creature_array**                  get_armies()
	{
		return m_armies;
	}
	int                                 get_active_creature_count(bool defender) const;
	t_creature_array&                   get_army(bool defender) const;
	void                                get_berserk_targets(t_combat_creature const& creature, t_combat_creature_list& result) const;
	t_combat_creature_list              get_breath_targets(t_combat_creature const& attacker, t_attackable_object const& target,
	                                                       t_map_point_2d const& start, t_map_point_2d const& end, bool unknown) const;
	int                                 get_base_height() const
	{
		return m_base_height;
	}
	t_town_image_level                  get_castle_level() const
	{
		return m_castle_level;
	}
	int                                 get_castle_row() const
	{
		return m_castle_row;
	}
	double                              get_castle_wall_bonus() const;
	int                                 get_wall_thickness() const; // in cells
	t_counted_ptr<t_castle_gate>        get_gate() const
	{
		return m_gate;
	}
	t_battlefield_cell&                 get_cell(t_map_point_2d const& position)
	{
		return m_map.get(t_level_map_point_2d(position, 0));
	}
	t_battlefield_cell const&           get_cell(t_map_point_2d const& position) const
	{
		return m_map.get(t_level_map_point_2d(position, 0));
	}
	t_combat_window*                    get_combat_window() const;
	t_combat_creature*                  get_creature(t_map_point_2d const& position) const;
	t_combat_creature*                  get_creature(int id) const;              // 0 if there is none
	t_counted_ptr<t_stationary_combat_object> get_stationary_object(int id) const; // 0 if there is none
	t_ai_combat_data_cache&             get_data_cache() const
	{
		return m_data_cache;
	}
	t_difficulty                        get_difficulty() const;
	t_combat_escape_data const&         get_escape_data() const
	{
		return *m_escape_data;
	}
	t_abstract_grail_data_source const& get_grail_data(bool defender) const;
	std::string                         get_help_text() const
	{
		return m_help_text;
	}
	int                                 get_magic_dampener_bonus(bool defender) const // a new function of the game, the name is a guess
	{
		return m_magic_dampener_bonus[defender];
	}
	double                              get_model_scale() const;
	std::list<t_attackable_object*>     get_multi_attack_targets(t_combat_creature const& attacker, t_attackable_object const& target,
	                                                             t_attack_angle const& angle, int range, bool unknown_1,
	                                                             bool unknown_2) const;
	std::list<t_attackable_object*>     get_multi_attack_targets(t_combat_creature const& attacker, t_attackable_object const& target,
	                                                             t_attack_angle const& angle, bool unknown_1, bool unknown_2) const;
	long                                get_last_battlefield_id() const;
	long                                get_new_battlefield_id();
	t_mouse_window*                     get_new_cursor(t_screen_point point);
	t_player*                           get_player(bool defender) const;
	t_player_color                      get_player_color(bool defender) const;
	t_player**                          get_players()
	{
		return m_players;
	}
	// New functions of the game, the name is a guess. Both players of a network game get the same numbers.
	long                                get_random_seed() const
	{
		return m_random->get_seed();
	}
	int                                 get_random(int creature_id_1, int creature_id_2, int purpose) const
	{
		return (*m_random)(creature_id_1, creature_id_2, purpose);
	}
	t_combat_random_number_generator&   get_random() const
	{
		return *m_random;
	}
	int                                 get_random(int minimum, int maximum, int creature_id_1, int creature_id_2, int purpose) const
	{
		return (*m_random)(minimum, maximum, creature_id_1, creature_id_2, purpose);
	}
	int                                 get_range_factor(t_combat_creature const& creature, t_combat_creature const& target) const;
	// Who is hit if the creature shoots at the target.
	t_combat_creature*                  get_ranged_target(t_combat_creature const& creature, t_combat_creature const& target) const;
	t_combat_creature*                  get_ranged_target(t_combat_creature const& creature, t_map_point_2d const& position,
	                                                      t_ranged_result& result, bool unknown,
	                                                      t_combat_creature const* ignored) const;
	int                                 get_retaliation_time_stamp() const;
	bool                                get_retreat_checked(bool defender) const
	{
		return m_retreat_checked[defender];
	}
	int                                 get_row_end(int row) const
	{
		return m_map.get_row_end(row);
	}
	int                                 get_row_start(int row) const
	{
		return m_map.get_row_start(row);
	}
	int                                 get_size() const
	{
		return m_map.get_size();
	}
	t_stationary_combat_object*         get_tower(t_map_point_2d const& position, t_combat_footprint const& footprint) const;
	t_screen_point const&               get_view_size() const;
	t_combat_state                      get_state() const
	{
		return m_state;
	}
	t_battlefield_window*               get_window() const
	{
		return m_window;
	}
	void                                invalidate(t_abstract_combat_object& object) const;
	bool                                is_computer_controlled(bool defender) const;
	bool                                is_computer_controlled(t_combat_creature const& creature) const;
	bool                                is_in_castle(t_map_point_2d const& position) const;
	bool                                is_sea_battle() const
	{
		return m_is_sea_battle;
	}
	bool                                is_valid(t_map_point_2d const& position) const
	{
		return m_map.is_valid(position);
	}
	void                                missile_strike(t_counted_ptr<t_combat_creature> attacker, t_map_point_2d position,
	                                                   t_missile_strike_data data);
	void                                left_button_down(t_screen_point const& point);
	void                                left_click(t_screen_point const& point);
	void                                move_object(t_abstract_combat_object& object, t_map_point_3d const& position);
	void                                move_object(t_abstract_combat_object& object, t_map_point_2d const& position)
	{
		move_object(object, t_map_point_3d(position, compute_terrain_height_under_object(object, position)));
	}
	t_combat_object_list::iterator       objects_begin()
	{
		return m_objects.begin();
	}
	t_combat_object_list::const_iterator objects_begin() const
	{
		return m_objects.begin();
	}
	t_combat_object_list::iterator       objects_end()
	{
		return m_objects.end();
	}
	t_combat_object_list::const_iterator objects_end() const
	{
		return m_objects.end();
	}
	bool                                off_map(int size, t_map_point_2d const& position) const;
	bool                                off_map(t_combat_object_base const& object, t_map_point_2d const& position) const;
	void                                place_object(t_counted_ptr<t_abstract_combat_object> object, t_map_point_3d const& position);
	void                                place_object(t_counted_ptr<t_abstract_combat_object> object, t_map_point_2d const& position);
	void                                preload(t_combat_actor& actor, t_combat_actor_action_id action, t_direction direction);
	void                                remove(t_combat_creature* creature);
	void                                launch_missile(t_missile_type type, t_combat_creature& creature, t_map_point_3d const& start,
	                                                   t_map_point_3d const& end,
	                                                   t_handler_2<t_counted_ptr<t_combat_creature>, t_map_point_2d> handler,
	                                                   t_combat_action_message const& message);
	long                                get_new_stationary_object_id();
	void                                remove_object(t_counted_ptr<t_abstract_combat_object> object);
	bool                                read(std::streambuf& stream, t_combat_context* context);
	void                                remove_creature_label(t_abstract_combat_object* label);
	void                                remove_threat(t_combat_creature* creature);
	void                                remove_viewer(t_battlefield_window* window)
	{
		if (m_window == window)
			m_window = 0;
	}
	void                                resolve_attacks();
	void                                right_click(t_screen_point const& point);
	void                                sanctuary_ended(bool defender);
	void                                set_creature_drawing_order(t_combat_creature& creature);
	void                                removed(t_attackable_obstacle* obstacle);
	void                                set_drawing_order(t_abstract_combat_object& object);
	void                                move_to_attack(t_abstract_combat_object* target, t_map_point_2d const& position, bool returns);
	void                                set_retreat_checked(bool defender, bool checked)
	{
		m_retreat_checked[defender] = checked;
	}
	void                                set_spell(t_counted_ptr<t_combat_spell> spell)
	{
		m_spell = spell;
	}
	void                                stamp(t_abstract_combat_object* object, t_combat_footprint const& footprint,
	                                          t_map_point_2d const& position);
	void                                start_animation(t_combat_creature& creature, t_spell spell, t_combat_action_message const& message);
	void                                start_animation(t_combat_creature& creature, t_spell spell, t_handler_1<t_window*> handler,
	                                                    t_combat_action_message const& message);
	void                                start_damage_spell(t_counted_ptr<t_combat_creature> caster, t_combat_creature& target, int damage,
	                                                       t_spell spell, t_combat_action_message const& message);
	void                                start_pre_action_animation(t_combat_creature& creature, t_spell spell,
	                                                               t_combat_action_message const& message);
	t_stationary_combat_object_list::const_iterator stationary_objects_begin() const
	{
		return m_stationary_objects.begin();
	}
	t_stationary_combat_object_list::const_iterator stationary_objects_end() const
	{
		return m_stationary_objects.end();
	}
	t_screen_point                      subcell_to_screen_point(t_map_point_3d const& position) const;
	void                                surrender(); // of the side that has to act
	void                                wait_action(); // lets the creature act later in the turn
	void                                unstamp(t_abstract_combat_object* object, t_combat_footprint const& footprint,
	                                            t_map_point_2d const& position);
	void                                update_state();
	void                                use_town_gate();
	bool                                write(std::streambuf& stream) const;

	t_abstract_combat_object*           attackable_hit_test(t_screen_point const& point) const;
	void                                cast_default_spell(t_screen_point const& point);
	// How much of its damage a creature deals to the cells around one. The cell may become that of the target.
	int                                 get_area_range_factor(t_combat_creature* target, t_map_point_2d& position, int radius) const;
	bool                                get_attack_angle(t_screen_point point, t_attackable_object* target, t_attack_angle& angle) const;
	t_combat_spell*                     get_default_spell() const;
	t_mouse_window*                     get_info_cursor() const;
	t_mouse_window*                     get_melee_cursor(t_screen_point point, t_attackable_object* target, std::string& help_text);
	t_mouse_window*                     get_move_cursor(t_map_point_2d const& position, std::string& help_text);
	t_mouse_window*                     get_normal_cursor() const;
	t_screen_point                      cell_to_screen_point(t_map_point_3d const& position) const;
	// Of the upper corner of a cell.
	t_screen_point                      cell_to_screen_point(t_map_point_2d const& position) const
	{
		return cell_to_screen_point(t_map_point_3d(position, get_cell_vertex(position).get_height()));
	}
	t_battlefield_cell_vertex const&    get_cell_vertex(t_map_point_2d const& position) const
	{
		return m_vertices.get(t_level_map_point_2d(position, 0));
	}
	t_combat_cursor_mode                get_preferred_action() const
	{
		return m_preferred_action;
	}
	t_mouse_window*                     get_ranged_cursor(t_combat_creature const* target, int factor, std::string& help_text);
	void                                select_targets(t_map_point_2d const& position, t_combat_creature const& attacker);
	void                                show_breath_targets(t_combat_creature& attacker, t_attackable_object& target,
	                                                        t_screen_point const& point);
	void                                show_multi_attack_targets(t_combat_creature& attacker, t_attackable_object& target,
	                                                              t_screen_point const& point, bool unknown);

private:
	unsigned char                                 m_unknown_024[0x2c - 0x24];
	t_creature_array*                             m_armies[2];
	unsigned char                                 m_unknown_034[0x50 - 0x34];
	int                                           m_base_height;
	unsigned char                                 m_unknown_054[0x60 - 0x54];
	t_town_image_level                            m_castle_level;
	int                                           m_castle_row;
	t_isometric_map<t_battlefield_cell>           m_map;
	t_isometric_vertex_map<t_battlefield_cell_vertex> m_vertices;
	unsigned char                                 m_unknown_0c0[0xd0 - 0xc0];
	t_combat_creature_list                        m_creatures;
	t_combat_cursor_mode                          m_preferred_action;
	unsigned char                                 m_unknown_0e0[0xe8 - 0xe0];
	mutable t_ai_combat_data_cache                m_data_cache;
	unsigned char                                 m_unknown_0ec[0x340 - 0xe8 - sizeof(t_ai_combat_data_cache)];
	t_counted_ptr<t_castle_gate>                  m_gate;
	unsigned char                                 m_unknown_344[0x350 - 0x344];
	std::string                                   m_help_text;
	unsigned char                                 m_unknown_360[0x36c - 0x360];
	bool                                          m_is_sea_battle;
	unsigned char                                 m_unknown_370[0x380 - 0x370];
	t_owned_ptr<t_combat_random_number_generator> m_random;
	int                                           m_magic_dampener_bonus[2]; // in percent, for the attacker and the defender
	unsigned char                                 m_unknown_38c[0x43c - 0x38c];
	int                                           m_next_stationary_object_id;
	unsigned char                                 m_unknown_440[0x448 - 0x440];
	t_combat_object_list                          m_objects; // those with a smaller depth stand behind
	unsigned char                                 m_unknown_454[0x468 - 0x454];
	t_player*                                     m_players[2];
	t_combat_escape_data const*                   m_escape_data;
	unsigned char                                 m_unknown_474[0x47c - 0x474];
	bool                                          m_retreat_checked[2]; // whether the computer has thought about it for the side
	unsigned char                                 m_unknown_47e[0x4e0 - 0x47e];
	t_counted_ptr<t_combat_spell>                 m_spell; // that the player casts now
	unsigned char                                 m_unknown_4e4[0x500 - 0x4e4];
	t_combat_state                                m_state;
	unsigned char                                 m_unknown_504[0x524 - 0x504];
	t_battlefield_window*                         m_window; // 0 if the player does not watch
	unsigned char                                 m_unknown_528[0x534 - 0x528];
	t_stationary_combat_object_list               m_stationary_objects;
};

int         get_area_attack_radius(t_combat_creature const& creature); // in cells
bool        is_hero_or_catapult(t_combat_creature const& creature); // the name is a guess
t_direction get_direction(t_combat_object_base const& object, t_map_point_2d position, t_combat_object_base const& target,
                          t_map_point_2d target_position);
inline t_direction get_direction(t_combat_object_base const& object, t_combat_object_base const& target)
{
	return get_direction(object, object.get_cell_position(), target, target.get_cell_position());
}

#endif
