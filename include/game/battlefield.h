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
#include <vector>

#include "ai_combat_data_cache.h"
#include "animation.h"
#include "attack.h"
#include "battlefield_cell.h"
#include "battlefield_metrics.h"
#include "battlefield_size.h"
#include "bitmap_cursor.h"
#include "cached_ptr.h"
#include "combat_action_message.h"
#include "combat_actor_action.h"
#include "combat_creature_list.h"
#include "combat_cursor_mode.h"
#include "combat_object_list.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "combat_random_number_generator.h"
#include "creature_type.h"
#include "difficulty.h"
#include "direction.h"
#include "handler.h"
#include "idle_processor.h"
#include "isometric_map.h"
#include "map_point_2d_list.h"
#include "map_rect_2d.h"
#include "missile_type.h"
#include "owned_ptr.h"
#include "player_color.h"
#include "quad.h"
#include "rational.h"
#include "sequence_loader.h"
#include "spell.h"
#include "timed_callback.h"
#include "town_image_level.h"
#include "town_type.h"

class t_abstract_combat_object;
class t_animation;
class t_abstract_grail_data_source;
class t_attack_angle_list;
class t_attackable_object;
class t_attackable_obstacle;
class t_battlefield_preset_map_in_game;
class t_battlefield_terrain_map;
class t_battlefield_window;
class t_button;
class t_cached_grail_data_source;
class t_castle_gate;
class t_combat_action_message;
class t_combat_actor;
class t_combat_actor_model;
class t_combat_area_shader;
class t_combat_castle;
class t_combat_context;
class t_combat_creature;
class t_combat_flinch;
class t_combat_footprint;
class t_combat_non_blocking_message_displayer;
class t_combat_object_model_cache;
class t_combat_path;
class t_combat_object_base;
class t_combat_object_model_cache;
class t_combat_spell;
class t_combat_target;
class t_combat_window;
class t_counted_animation;
class t_creature_array;
class t_hero;
class t_mouse_window;
class t_player;
class t_stationary_combat_object;
class t_timed_window;
class t_window;

struct t_attack_angle;
struct t_combat_escape_data;
struct t_skill;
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
	k_message_icon_none = -1,
	k_message_icon_damage,
	k_message_icon_killed,
	k_message_icon_resurrected,
	k_message_icon_stoned,
	k_message_icon_guardian_angel,
	k_message_icon_spell_points,
	k_message_icon_good_luck,
	k_message_icon_bad_luck,
	k_message_icon_absorbed,

	k_message_icon_count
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
	k_combat_state_none,
	k_combat_state_automatic_turn,
	k_combat_state_player_turn,
	k_combat_state_remote_turn, // on the other computer
	k_combat_state_unknown_4,
	k_combat_state_action,
	k_combat_state_ended
};

int const k_melee_cursor_count = 16;

typedef std::list<t_counted_ptr<t_stationary_combat_object> > t_stationary_combat_object_list;

class t_battlefield : public t_counted_object, public t_idle_processor
{
public:
	class t_end_damage_spell_data
	{
	public:
		t_end_damage_spell_data(t_combat_creature* creature, t_spell spell, t_combat_action_message const& message);

		t_combat_creature*             get_creature() const;
		t_combat_action_message const& get_message() const;
		t_spell                        get_spell() const;

	private:
		t_combat_creature*      m_creature;
		t_spell                 m_spell;
		t_combat_action_message m_message;
	};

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

	t_battlefield(t_combat_context& context, t_screen_point const& view_size, t_battlefield_terrain_map& map, t_combat_window* window,
	              std::vector<t_cached_ptr<t_battlefield_preset_map_in_game> > const& preset_maps, bool is_sea_battle,
	              t_combat_escape_data const* escape_data, int seed);
	t_battlefield(t_combat_context& context, t_screen_point const& view_size, t_battlefield_terrain_map& map, t_combat_window* window,
	              std::vector<t_cached_ptr<t_battlefield_preset_map_in_game> > const& preset_maps, bool is_sea_battle,
	              int const* magic_dampener_bonus, t_combat_escape_data const* escape_data, t_town_image_level castle_level,
	              t_town_type town_type, bool unknown, int seed);
	t_battlefield(t_creature_array* attacker, t_creature_array* defender, t_combat_escape_data const& escape_data, int seed); // to be read
	virtual ~t_battlefield();

	virtual void on_idle();

	static void                         adjust_for_charging_bonus(int& damage, int distance)
	{
		if (distance > 500)
			damage = damage * (distance * 10 / 350 + 85) / 100;
	}

	void                                add(t_combat_creature* creature);
	void                                add_attack(t_combat_creature* attacker, t_attackable_object* target, bool is_ranged,
	                                               t_combat_action_message const& message);
	void                                add_drift_window(t_timed_window* window);
	t_abstract_combat_object*           attackable_hit_test(t_screen_point const& point) const;
	void                                begin_attack(t_combat_creature& target, bool unknown);
	bool                                begin_move(t_map_point_2d const& position);
	bool                                begin_move(t_map_point_2d const& position, t_handler_1<t_combat_creature&> handler);
	void                                begin_ranged_attack(t_combat_creature* target);
	void                                begin_ranged_attack(t_map_point_2d const& target);
	bool                                begin_ranged_attack(t_combat_target const& target);
	int                                 calculate_surrender_cost(bool defender) const;
	void                                cancel_spell();
	void                                cast_default_spell(t_screen_point const& point);
	bool                                can_place(t_map_point_2d const& position, int size) const;
	bool                                can_retreat(bool defender, std::string* text) const;
	bool                                can_see_cell(t_combat_creature const& creature, t_map_point_2d const& position,
	                                                 t_ranged_result& result) const;
	bool                                can_see_subcell(t_combat_creature const& creature, t_map_point_2d const& position,
	                                                    t_ranged_result& result) const;
	bool                                can_surrender(bool defender, std::string* text) const;
	t_screen_point                      cell_to_screen_point(t_map_point_3d const& position) const;
	// Of the upper corner of a cell.
	t_screen_point                      cell_to_screen_point(t_map_point_2d const& position) const
	{
		return cell_to_screen_point(t_map_point_3d(position, get_cell_vertex(position).get_height()));
	}
	t_combat_cursor_mode                get_preferred_action() const
	{
		return m_cursor_mode;
	}
	void                                change_model(t_combat_creature& creature, t_cached_ptr<t_combat_actor_model> model);
	bool                                can_force_surrender(bool defender, t_hero*& hero, t_skill& skill) const;
	void                                check_gate_close();
	void                                close_creature_dialog();
	void                                creature_dialog_closed();
	t_wall_bonus                        crosses_wall(t_map_point_2d const& start, t_map_point_2d const& end) const;
	void                                cursor_mode_menu(t_button* button);
	void                                defend();
	void                                end_combat();
	void                                end_dialog_delay();
	void                                end_damage_spell(t_window* window, t_end_damage_spell_data data);
	void                                end_walk(t_combat_creature& creature);
	bool                                get_acting_side() const;
	int                                 get_area_range_factor(t_combat_creature* creature, t_map_point_2d& target, int size) const;
	bool                                get_area_range_target(t_combat_creature* creature, t_map_point_2d& target, int size) const;
	bool                                get_attack_angle(t_screen_point point, t_attackable_object* target, t_attack_angle& angle) const;
	void                                get_attack_angles(t_combat_creature const& creature, t_attackable_object const& target,
	                                                      t_attack_angle_list& result) const;
	t_map_point_3d                      get_cell_center(t_map_point_2d const& position) const
	{
		t_map_point_3d result(position, 0);

		result <<= 4;
		result += k_half_battlefield_cell;
		result.height = compute_terrain_height(result);
		return result;
	}
	t_battlefield_cell_vertex const&    get_cell_vertex(t_map_point_2d const& position) const
	{
		return m_vertices.get(t_level_map_point_2d(position, 0));
	}
	t_quad<t_battlefield_cell_vertex const&> get_cell_vertex_quad(t_map_point_2d const& position) const
	{
		t_level_map_point_2d point(position, 0);

		t_battlefield_cell_vertex const& top = m_vertices.get(point);
		point.row++;
		t_battlefield_cell_vertex const& left = m_vertices.get(point);
		point.column++;
		t_battlefield_cell_vertex const& bottom = m_vertices.get(point);
		point.row--;
		t_battlefield_cell_vertex const& right = m_vertices.get(point);

		return t_quad<t_battlefield_cell_vertex const&>(left, top, right, bottom);
	}
	t_combat_spell*                     get_default_spell() const;
	long                                get_last_battlefield_id() const;
	t_mouse_window*                     get_info_cursor() const;
	t_mouse_window*                     get_melee_cursor(t_screen_point point, t_attackable_object* target, std::string& text);
	t_mouse_window*                     get_move_cursor(t_map_point_2d const& position, std::string& text);
	t_combat_creature*                  get_movement_shading_creature() const;
	t_mouse_window*                     get_normal_cursor() const;
	t_combat_path_data const&           get_path_point(t_map_point_2d const& position) const;
	t_map_point_2d_list                 get_placement_points(t_map_point_2d const& position, t_combat_creature& creature, int radius);
	t_player*                           get_player(bool defender) const;
	t_mouse_window*                     get_ranged_cursor(t_combat_creature const* target, int damage, std::string& text);
	int                                 get_turns_to_reach(t_combat_creature const* creature, t_map_point_2d const& position) const;
	int                                 get_wall_thickness() const;
	void                                hide_movement_shading();
	bool                                is_in_castle(t_map_point_2d const& position) const;
	bool                                is_sanctuary_blocked(bool defender) const;
	void                                initialize_cell_map(t_battlefield_terrain_map const& map);
	void                                initialize_cell_vertex_map(t_battlefield_terrain_map const& map);
	void                                lost_remote_player(bool defender);
	void                                missile_impact(t_combat_creature& attacker, t_direction direction,
	                                                   t_counted_ptr<t_combat_creature> target, bool is_physical_attack,
	                                                   t_combat_action_message message);
	void                                move_to_attack(t_abstract_combat_object* target, t_map_point_2d const& position, bool returns);
	void                                open_gate(t_handler handler);
	void                                open_spellbook(t_window* window);
	void                                preload_flinch(t_combat_creature& creature);
	void                                preload_flinch(t_combat_creature& creature, t_direction direction);
	void                                remote_action_started(unsigned int action_id);
	void                                sanctuary_cast(bool defender);
	void                                select_next_creature();
	void                                select_targets(t_combat_creature_list const& targets);
	void                                select_targets(t_map_point_2d const& position, int radius);
	void                                select_targets(t_map_point_2d const& position, t_combat_creature const& attacker);
	void                                set_auto_combat(bool defender, bool enabled);
	void                                set_buttons();
	void                                set_combat_window(t_combat_window* window);
	void                                set_current_action(t_combat_actor& actor, t_combat_actor_action_id action, int frame);
	void                                set_current_direction(t_combat_actor& actor, t_direction direction);
	void                                set_current_direction_and_action(t_combat_actor& actor, t_direction direction,
	                                                                     t_combat_actor_action_id action, int frame);
	void                                set_current_frame_num(t_combat_actor& actor, int frame);
	void                                set_cursor_mode(t_combat_cursor_mode mode);
	void                                set_influences();
	void                                show_breath_targets(t_combat_creature& creature, t_attackable_object& target,
	                                                        t_screen_point const& point);
	void                                show_movement_shading(t_combat_creature* creature);
	void                                show_multi_attack_targets(t_combat_creature& creature, t_attackable_object& target,
	                                                              t_screen_point const& point, bool unknown);
	void                                surrender();
	void                                update_movement_shading();
	void                                wait_action();
	void                                add_prompt(t_combat_creature& creature, std::string const& text);
	void                                animation_ended(t_counted_animation* animation);
	void                                animation_started(t_counted_animation* animation);
	void                                begin_action(bool);
	// The creature goes along the path. The handler is called when it has arrived.
	bool                                begin_move(t_combat_creature& creature, t_combat_path& path, t_map_point_2d destination,
	                                               t_handler_1<t_combat_creature&> handler, t_combat_action_message const& message);
	void                                begin_spell(t_combat_creature const* target);
	void                                begin_spell(t_combat_creature const* target, t_handler_1<t_combat_creature&> handler,
	                                                t_handler_1<t_combat_creature&> end_handler, t_combat_action_message const& message);
	void                                begin_spell(t_map_point_2d const& target);
	// Returns false if the target has resisted.
	bool                                cast_spell(t_combat_creature const& caster, t_combat_creature& target, t_spell spell,
	                                               t_combat_action_message const& message, int power);
	void                                check_gate_close();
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
	t_cached_ptr<t_animation>           get_spell_cursor_animation() const
	{
		return m_spell_cursor_animation;
	}
	void                                select_target(t_combat_creature* target);
	void                                select_targets(t_combat_creature_list const& targets);
	void                                add_action(t_handler action, bool unknown);
	void                                add_damage_text(t_combat_creature const& creature, int damage, int losses);
	void                                add_gate(t_stationary_combat_object* object);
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
	void                                end_walk(t_combat_creature& creature);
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
	t_combat_creature_list              get_area_targets(t_map_point_2d const& point, t_combat_creature const& attacker) const;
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
	// Whether a spell for the cells around one can begin there. The position may change to that of the creature under the mouse.
	bool                                get_area_range_target(t_combat_creature* creature, t_map_point_2d& position, int radius) const;
	t_map_point_3d                      get_cell_center(t_map_point_2d const& position) const
	{
		t_map_point_3d result(::get_cell_center(position), 0);

		result.height = compute_terrain_height(result);
		return result;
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
	t_mouse_window*                     get_normal_cursor() const;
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
	t_point_2d<t_rational<int> > get_logical_point(t_screen_point const& point) const
	{
		t_point_2d<t_rational<int> > const& ratio = get_view_ratio();

		return t_point_2d<t_rational<int> >(t_rational<int>(point.x) / ratio.x, t_rational<int>(point.y) / ratio.y);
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
		return (*m_random)(creature_id_1, creature_id_2, purpose) % (maximum - minimum + 1) + minimum;
	}
	// The cells near a point where the creature can stand. `radius` is in parts of a cell.
	t_map_point_2d_list                 get_placement_points(t_map_point_2d const& center, t_combat_creature& creature, int radius);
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
	int                                 get_row_end(int row) const
	{
		return m_map.get_row_end(row);
	}
	t_stationary_combat_object*         get_tower(t_map_point_2d const& position, t_combat_footprint const& footprint) const;
	t_point_2d<t_rational<int> > const& get_view_ratio() const
	{
		return get_battlefield_view_size(m_view_size).ratio;
	}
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
	bool                                gate_is_blocked() const; // by a creature that stands in it
	bool                                gate_is_open() const;
	t_map_point_2d                      get_gate_position() const;
	t_map_rect_2d                       get_gate_rect() const;
	// In which directions a creature cannot go from a cell without a fight.
	void                                get_impeded_angles(t_combat_creature const& creature, t_map_point_2d const& position,
	                                                       bool* result) const;
	t_town_image_level                  get_castle_level() const
	{
		return m_castle_level;
	}
	int                                 get_castle_row() const
	{
		return m_castle_row;
	}
	bool                                has_gate() const;
	bool                                is_computer_controlled(bool defender) const;
	bool                                is_computer_controlled(t_combat_creature const& creature) const;
	bool                                is_sanctuary_blocked(bool defender) const; // it was cast too short ago
	bool                                is_sea_battle() const
	{
		return m_is_sea_battle;
	}
	bool                                is_in_castle(t_map_point_2d const& position) const;
	bool                                is_valid(t_map_point_2d const& position) const
	{
		return m_map.is_valid(position);
	}
	void                                mark_gate(bool is_open);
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
	void                                place_obstacle(t_combat_object_model_cache const& model, t_map_point_2d const& position);
	void                                preload(t_combat_actor& actor, t_combat_actor_action_id action, t_direction direction);
	void                                preload_flinch(t_combat_creature& creature);
	void                                preload_flinch(t_combat_creature& creature, t_direction direction);
	void                                remove(t_combat_creature* creature);
	void                                launch_missile(t_missile_type type, t_combat_creature& creature, t_map_point_3d const& start,
	                                                   t_map_point_3d const& end,
	                                                   t_handler_2<t_counted_ptr<t_combat_creature>, t_map_point_2d> handler,
	                                                   t_combat_action_message const& message);
	long                                get_new_stationary_object_id();
	void                                place_obstacle(t_combat_object_model_cache const& model, t_map_point_2d const& position);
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
	void                                sanctuary_cast(bool defender);
	void                                sanctuary_ended(bool defender);
	void                                set_creature_drawing_order(t_combat_creature& creature);
	void                                remove_gate(t_stationary_combat_object* object);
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
	bool                                begin_move(t_combat_creature& creature, t_combat_path& path, t_map_point_2d position,
	                                               t_handler_1<t_combat_creature&> handler, t_combat_action_message const& message);

protected:
	// An action that waits until all animations have ended.
	struct t_delayed_action
	{
		t_handler handler;
		bool      unknown_4;
	};

	typedef t_isometric_vertex_map<t_battlefield_cell_vertex> t_vertex_map;

	void                                begin_area_effect_attack(t_combat_creature& creature, t_map_point_3d const& target, bool);
	void                                begin_melee_attack(t_combat_creature& creature, t_attackable_object& target, bool, bool);
	void                                begin_melee_retaliation(bool unknown);
	void                                begin_ranged_attack(t_combat_creature& creature, t_combat_creature& target, bool);
	void                                begin_ranged_attack(t_combat_creature& creature, t_map_point_3d const& target, bool);
	void                                begin_ranged_retaliation();
	void                                begin_spell(t_direction direction, t_handler_1<t_combat_creature&> handler,
	                                                t_handler_1<t_combat_creature&> end_handler, t_combat_action_message const& message);
	void                                begin_throw_potion(t_direction direction);
	t_combat_flinch*                    check_breath(t_combat_creature& creature, t_attackable_object& target, t_combat_flinch* flinch,
	                                                 t_combat_action_message const& message);
	bool                                check_regeneration(t_combat_creature& creature);
	void                                choose_action();
	void                                choose_berserk_melee_action();
	void                                choose_berserk_ranged_action();
	void                                clear();
	void                                create_missile(t_combat_creature& creature, t_map_point_3d target, bool);
	void                                end_melee_attack(int distance, bool unknown);
	void                                end_pre_action_animation(t_window* window, t_combat_creature& creature);
	void                                end_ranged_attack(int unknown);
	void                                end_strike_and_return(t_combat_creature& creature, t_direction direction);
	bool                                begin_move(t_combat_creature& creature, t_combat_path& path, t_map_point_2d position,
	                                               t_handler_1<t_combat_creature&> handler, t_combat_action_message const& message);
	int                                 get_ranged_damage(t_combat_creature const& creature, t_combat_creature const& target) const;
	t_map_point_2d                      get_waypoint(t_map_point_2d const& position) const;
	void                                initialize(int seed);
	void                                initialize_map(t_combat_context& context, t_battlefield_terrain_map& map,
	                                                   t_cached_ptr<t_combat_castle> castle,
	                                               std::vector<t_cached_ptr<t_battlefield_preset_map_in_game> > const& preset_maps,
	                                               t_town_type town_type);
	void                                initialize_morale();
	t_handler_1<t_combat_creature&>     multi_attack(t_combat_creature& creature, t_attackable_object& target, bool,
	                                                 t_combat_action_message const& message, bool unknown);
	void                                place_castle(t_combat_castle const& castle, std::vector<t_combat_object_model_cache> const& models,
	                                                 t_town_type town_type);
	bool                                raw_cell_hit_test(t_point_2d<t_rational<int> > const& point, t_map_point_2d& cell) const;
	bool raw_cell_hit_test(t_screen_point const& point, t_map_point_2d& cell) const
	{
		return raw_cell_hit_test(get_logical_point(point), cell);
	}
	void                                remove_drift_window(t_window* window);
	void                                select(t_combat_creature& creature, bool selected);
	t_combat_creature*                  select_next_creature(bool defender);
	bool                                set_acting(t_combat_creature* creature);
	void                                set_cursor_frame(t_map_point_2d const& position, t_bitmap_cursor& cursor) const;
	void                                set_forbidden_cells();
	void                                set_preset_passability_maps(
		std::vector<t_cached_ptr<t_battlefield_preset_map_in_game> > const& preset_maps);
	void                                set_transparency();
	bool                                shackles_of_war_present(bool defender, std::string* text) const;
	void                                update_morale();
	void                                update_retaliation();

	t_counted_ptr<t_combat_creature>                  m_acting_creature;
	t_creature_array*                                 m_armies[2];
	std::list<t_counted_ptr<t_attackable_obstacle> >  m_attackable_obstacles;
	std::list<t_attack>                               m_attacks;
	bool                                              m_auto_combat[2];
	int                                               m_base_height;
	t_bitmap_cursor                                   m_blocked_cursor;
	int                                               m_castle_inside_row;
	t_town_image_level                                m_castle_level;
	int                                               m_castle_row;
	t_isometric_map<t_battlefield_cell>               m_map;
	t_vertex_map                                      m_vertices;
	t_counted_ptr<t_combat_window>                    m_combat_window;
	t_combat_object_list                              m_creature_labels;
	t_combat_creature_list                            m_creatures;
	t_combat_cursor_mode                              m_cursor_mode;
	t_counted_ptr<t_combat_creature>                  m_shading_creature; // whose reach is shown
	t_counted_ptr<t_combat_creature>                  m_unknown_0e4;
	mutable t_ai_combat_data_cache                    m_data_cache;
	t_counted_ptr<t_combat_spell>                     m_default_spell;
	t_owned_ptr<t_combat_non_blocking_message_displayer> m_message_displayer;
	bool                                              m_attack_has_ended;
	bool                                              m_is_dialog_delay;
	t_timed_callback                                  m_dialog_delay_callback;
	int                                               m_distance;
	std::list<t_counted_ptr<t_timed_window> >         m_drift_windows;
	t_handler_1<t_combat_creature&>                   m_end_animation_handler;
	bool                                              m_unknown_328[2];
	t_combat_creature_list                            m_unknown_32c;
	t_bitmap_cursor                                   m_fly_cursor;
	t_counted_ptr<t_castle_gate>                      m_gate;
	t_owned_ptr<t_cached_grail_data_source>           m_grail_data[2];
	bool                                              m_has_acted;
	std::string                                       m_help_text;
	t_counted_ptr<t_window>                           m_creature_dialog;
	t_bitmap_cursor                                   m_info_cursor;
	bool                                              m_is_sea_battle;
	bool                                              m_is_town_battle;
	unsigned int                                      m_remote_action_id;
	unsigned int                                      m_action_id;
	t_counted_ptr<t_combat_creature>                  m_last_moused_creature;
	bool                                              m_next_side_is_defender;
	t_owned_ptr<t_combat_random_number_generator>     m_random;
	int                                               m_magic_dampener_bonus[2]; // in percent, for the attacker and the defender
	t_bitmap_cursor                                   m_melee_cursors[k_melee_cursor_count];
	int                                               m_initial_morale[2];
	t_counted_ptr<t_combat_area_shader>               m_area_shader;
	t_timed_callback                                  m_shading_callback;
	long                                              m_next_battlefield_id;
	long                                              m_next_stationary_object_id;
	t_bitmap_cursor                                   m_normal_cursor;
	t_combat_object_list                              m_objects; // those with a smaller depth stand behind
	int                                               m_morale[2];
	std::list<t_delayed_action>                       m_delayed_actions;
	t_player*                                         m_players[2];
	t_combat_escape_data const*                       m_escape_data;
	bool                                              m_lost_remote_player[2];
	t_handler                                         m_resolve_attacks_handler;
	bool                                              m_retreat_checked[2];
	std::list<t_counted_animation*>                   m_animations;
	int                                               m_animation_count;
	int                                               m_sanctuary_speeds[2];
	int                                               m_sanctuary_turns[2];
	t_combat_creature_list                            m_selected_creatures;
	t_sequence_loader                                 m_sequence_loader;
	t_bitmap_cursor                                   m_shoot_cursor;
	t_counted_ptr<t_combat_spell>                     m_spell; // that the player casts now
	t_bitmap_cursor                                   m_spell_cannot_cast_cursor;
	t_counted_ptr<t_mouse_window>                     m_spell_cursor;
	t_cached_ptr<t_animation>                         m_spell_cursor_animation;
	t_map_point_2d                                    m_start_position; // of the acting creature
	t_combat_state                                    m_state;
	t_counted_ptr<t_abstract_combat_object>           m_target;
	t_map_point_3d                                    m_target_position;
	t_bitmap_cursor                                   m_tower_cursor;
	int                                               m_turn;
	t_battlefield_view_size_id                        m_view_size;
	t_battlefield_window*                             m_window; // 0 if the player does not watch
	bool                                              m_waits_for_remote_action;
	t_bitmap_cursor                                   m_walk_cursor;
	t_stationary_combat_object_list                   m_stationary_objects;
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
