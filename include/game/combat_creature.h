// A creature or a hero on the battlefield.
//
// Evidence: the virtual functions stand in the order of the tables 0x00982430 to
// 0x00982540; every other declaration is from the debug map, and so are the names of the short
// functions that have no code of their own in the executable. The members come from the
// constructors, from initialize (0x005ebbe0), check_influences (0x005f12f0) and read (0x005f97a0).
// They stand in the order of the alphabet, and that is how several names were chosen.
#ifndef COMBAT_CREATURE_H
#define COMBAT_CREATURE_H

#include <list>
#include <map>
#include <streambuf>
#include <string>
#include <vector>

#include "abstract_combat_creature.h"
#include "artifact_spell_immunity.h"
#include "attackable_object.h"
#include "cached_ptr.h"
#include "combat_actor.h"
#include "combat_creature_list.h"
#include "combat_cursor_mode.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "creature_ability.h"
#include "handler.h"
#include "map_point_2d.h"
#include "missile_type.h"
#include "owned_ptr.h"
#include "spell.h"
#include "uncopyable.h"

class t_animated_window;
class t_animation;
class t_combat_ai_melee_action;
class t_combat_label;
class t_combat_path_finder;
class t_playing_sound;
class t_sound;
class t_spell_effect_window;
class t_stationary_combat_object;
class t_threat_footprint;
class t_window;
struct t_attack_angle;
struct t_combat_creature_ai_data;
struct t_pixel_24;

enum t_wall_bonus;

// The two models that a hero gets by a cheat. The first moves 15000 farther, the second at most
// 1200, and both have abilities.
//
// Evidence: hero_model_cheat (0x00632900) sets the state with get_adam_model and
// get_jack_model. get_combat_movement (0x005efba0) has the numbers, and get_missile_type
// (0x005efa50) knows only the second.
enum t_cheating_state
{
	k_cheating_none,
	k_cheating_adam,
	k_cheating_jack
};

class t_spell_list : public std::list<t_spell>
{
}; // SIZE(t_spell_list, 0xc)

struct t_creature_influence;

class t_influence_list : public std::list< t_counted_ptr<t_creature_influence> >
{
}; // SIZE(t_influence_list, 0xc)

// What a creature gets from another one that stands near it.
struct t_creature_influence_bonus
{
	t_creature_influence_bonus();

	std::vector<t_creature_ability>        abilities;
	int                                    defense; // the numbers from here to speed come from artifacts
	int                                    luck;
	int                                    morale;
	int                                    movement;
	int                                    offense;
	int                                    speed;
	int                                    spell_cost; // a percentage that is added, below 0 for cheaper spells
	std::vector<t_spell>                   spells;
	std::vector<t_artifact_spell_immunity> immunities;
	bool                                   is_binding; // the target is held as long as the source stays: set_binding gives it
	int                                    tactics_defense; // the numbers from here come from skills of the hero, but for one
	int                                    leadership_luck;
	int                                    leadership_morale;
	int                                    magic_resistance; // from artifacts
	int                                    tactics_offense;
	int                                    tactics_move;
	int                                    tactics_speed;
}; // SIZE(t_creature_influence_bonus, 0x6c)

// One end of an influence. Both creatures keep one in a list, and each knows its counterpart there.
struct t_creature_influence : public t_counted_object, public t_creature_influence_bonus
{
	t_creature_influence(t_creature_influence_bonus const& bonus, t_combat_creature* new_creature);

	t_counted_ptr<t_combat_creature> creature; // at the other end
	t_influence_list::iterator       position; // of the counterpart
}; // SIZE(t_creature_influence, 0x7c)

int const k_haste_speed = 3; // what haste adds
int const k_haste_movement = 900;
int const k_breath_range = 9;    // in cells, beyond the range of its other attacks
int const k_sanctuary_turns = 6; // that it lasts

// The two ways in which a creature attacks and is attacked. The functions ask with a bool,
// `ranged`, and that is the index of the arrays, too. The names are ours.
int const k_melee_attack = 0;
int const k_ranged_attack = 1;
int const k_attack_type_count = 2;

class t_combat_creature : public t_combat_actor,
						  public t_abstract_combat_creature,
						  public t_attackable_object,
						  public t_uncopyable
{
public:
	typedef std::map<t_combat_creature const* const, int> t_effect_map; // what an attack does to each creature

	t_combat_creature(t_battlefield& battlefield); // for a saved game
	t_combat_creature(t_battlefield& battlefield, t_creature_stack* stack, int place, t_creature_array const* army, double scale,
	                  bool defender);

	// of t_abstract_target and t_has_defense
	virtual float get_defense_bonus(bool ranged) const;

	// of t_attackable_object
	virtual int                             add_damage(int damage, t_combat_creature* attacker, bool luck_applies, bool is_permanent,
	                                                   t_combat_action_message const& message);
	virtual void                            add_poison(int damage, t_combat_creature const& attacker);
	virtual void                            apply_damage(t_battlefield& battlefield, bool show);
	virtual bool                            begin_panic(t_combat_creature const& attacker);
	virtual bool                            can_retaliate(t_combat_creature const& attacker, bool ranged, int time) const;
	virtual void                            check_blocking();
	virtual bool                            check_guardian_robe();
	virtual void                            flinch(t_combat_creature const& attacker, t_combat_action_message const& message);
	virtual t_abstract_combat_object const* get_const_object() const;
	virtual std::string                     get_object_name() const;
	virtual t_combat_object_list            get_objects() const;
	virtual int                             get_total_hits(bool permanent = false, t_spell ignored_spell = k_spell_none) const;
	virtual bool                            is_alive() const;
	virtual bool                            is_blocking_attack() const
	{
		return m_blocking;
	}
	virtual bool is_giant() const;
	virtual void preload_flinch(t_combat_creature const& attacker);

	// of t_abstract_combat_creature
	virtual int   get_combat_movement() const;
	virtual int   get_damage_high() const;
	virtual int   get_damage_low() const;
	virtual int   get_hit_points() const;
	virtual int   get_luck() const;
	virtual float get_offense(bool ranged) const;
	virtual int   get_speed() const;
	virtual int   get_spell_cost(t_spell spell) const;
	virtual bool  has_ability(t_creature_ability ability) const;
	virtual bool  is_native_terrain(t_terrain_type terrain) const;

	virtual bool                                get_controller() const;
	virtual t_abstract_grail_data_source const& get_grail_data() const;
	virtual int                                 get_magic_resistance(t_spell spell) const;
	virtual void set_spell(t_spell spell, t_combat_action_message const& message, int power, t_spell_source source);

	// of t_combat_actor
	virtual bool                 blocks_movement() const;
	virtual bool                 can_be_attacked() const;
	virtual t_attackable_object* get_attackable_object();
	virtual int                  get_depth() const;
	virtual int                  get_normal_alpha() const;
	virtual t_combat_object_type get_object_type() const;
	virtual bool                 is_creature() const;
	virtual bool                 is_elevated() const;
	virtual bool                 is_underlay() const;
	virtual void                 on_battlefield_destruction();
	virtual void                 on_moved(bool cell_changed);
	virtual void                 on_moving();
	virtual void                 on_placed();
	virtual void                 on_removed();
	virtual void                 on_turned();
	virtual void                 on_turning();
	virtual bool                 read(t_combat_reader& reader);
	virtual void                 set_alpha(t_battlefield& battlefield, int alpha);
	virtual bool                 write(t_combat_writer& writer) const;

	void add_creatures(int hits);
	void add_martyr_client(t_counted_ptr<t_combat_creature> client);
	void add_movement(int amount);
	int                      adjust_attack_damage(int damage, t_attackable_object const& target, bool ranged, int distance,
	                                              t_wall_bonus wall_bonus) const;
	void                       animate_death(bool show, t_combat_action_message const& message);
	void                       append_handler(t_handler_1<t_combat_creature&> handler);
	void                       apply_damage(bool show);
	bool                       can_use_rebirth() const;
	void                       change_active_spell_effect();
	void                       change_morale(int amount);
	void                       change_spell_points(int amount);
	bool                       check_cowardice(t_combat_creature const& target) const;
	bool                       check_flinch(t_combat_action_message const& message);
	bool                       check_influence(t_combat_creature* target);
	void                       check_influences();
	void                       check_morale();
	void                       clear_ai_variables();
	void                       clear_all_spells(t_combat_action_message const& message);
	void                       clear_bindings();
	void                       clear_influence();
	void                       clear_martyr_clients();
	void                       clear_spell(t_spell spell, t_combat_action_message const& message);
	void                       decrement_durations();
	void                       expend_shot();
	void                       fade_in(t_combat_action_message const& message);
	void                       fade_out(t_combat_action_message const& message);
	void                       fade_out(t_handler handler, t_combat_action_message const& message);
	t_spell_list const&        get_active_spells() const;
	int                        get_adjusted_number(int damage) const;
	int                        get_adjusted_speed() const;
	t_combat_creature_ai_data& get_ai_data() const;
	double                     get_ai_estimated_value(t_spell spell) const;
	double                     get_ai_melee_reduction() const;
	double                     get_ai_melee_value_per_hit() const;
	double                     get_ai_move_value(int movement) const;
	double                     get_ai_ranged_reduction() const;
	double                     get_ai_ranged_value_per_hit() const;
	double                     get_ai_speed_value(int speed, int morale) const;
	double                     get_ai_spellcasting_value_per_hit() const;
	double                     get_ai_tactics_value_per_hit() const;
	double                     get_ai_value(int damage) const;
	double                     get_ai_value_per_action() const;
	double                     get_ai_value_per_hit() const;
	t_combat_actor_action_id   get_animation_action() const;
	t_screen_point             get_animation_position(t_animation const* animation) const;
	int                        get_arc_attack() const; // in degrees
	int                        get_arc_threat() const;
	int                        get_attack_range() const;
	int                        get_attacks(bool ranged) const;
	int                        get_base_luck() const;
	long                       get_battlefield_id() const;
	t_battlefield&             get_battlefield() const;
	t_combat_creature*         get_closest_melee_target() const;
	double                     get_combat_value() const;
	int     get_damage(t_attackable_object const& target, bool ranged, int distance, t_wall_bonus wall_bonus) const;
	double  get_damage_decrease_ai_value(double amount) const;
	double  get_damage_decrease_ai_value(double amount, bool ranged) const;
	int     get_damage_high(t_spell added, t_spell removed) const;
	double  get_damage_increase_ai_value(double amount) const;
	double  get_damage_increase_ai_value(double amount, bool ranged) const;
	int     get_damage_low(t_spell added, t_spell removed) const;
	t_spell get_default_spell() const;
	double  get_defense_decrease_ai_value(double factor, bool ranged) const;
	double  get_defense_increase_ai_value(double factor, bool ranged) const;
	int     get_edge_distance(t_map_point_2d const& position) const;
	int     get_edge_distance(t_combat_object_base const& object) const;
	int     get_edge_distance(t_combat_object_base const& object, t_map_point_2d const& position) const;
	int     get_edge_subcell_distance(t_map_point_2d const& position) const;
	int     get_hit_points(t_spell ignored_spell) const;
	t_map_point_2d           get_impact_point(t_map_point_2d const& end, t_map_point_2d const& start) const;
	void                     get_interfere_with_list(t_combat_creature_list& result) const;
	void                     get_interfere_with_list(t_combat_creature_list& result, t_map_point_2d const& position,
	                                                 t_direction direction) const;
	void            get_interfered_by_list(t_combat_creature_list& result) const;
	void            get_interfered_by_list(t_combat_creature_list& result, t_map_point_2d const& position) const;
	double          get_interference_bonus() const;
	int             get_effect_duration(t_spell spell) const;
	t_combat_label* get_label() const;
	int             get_luck_without_spells() const;
	t_counted_ptr<t_combat_creature>        get_magic_leech_client() const;
	int                                     get_magic_resistance(t_combat_creature const& caster, t_spell spell) const;
	t_counted_ptr<t_combat_creature>        get_martyr_protector() const;
	t_counted_ptr<t_combat_ai_melee_action> get_melee_action() const;
	int                                     get_melee_damage(t_attackable_object const& target, int distance) const;
	void                     get_melee_effect(t_combat_creature const& target, int distance, t_effect_map& result) const;
	void                     get_melee_effect(t_combat_creature const& target, int distance, t_effect_map& result,
	                                          t_attack_angle const& angle, t_map_point_2d const& position) const;
	void                     get_melee_exchange_effect(t_combat_creature const& target, int distance, t_effect_map& result,
	                                                   t_attack_angle const& angle, t_map_point_2d const& position,
	                                                   bool retaliates) const;
	void                     get_melee_exchange_effect(t_combat_creature const& target, int distance, t_effect_map& result,
	                                                   t_attack_angle const& angle, t_map_point_2d const& position, bool retaliates,
	                                                   bool attacker_first, bool target_first) const;
	t_pixel_24 const&     get_message_color() const;
	t_missile_type        get_missile_type() const;
	int                   get_guardian_robe() const; // how many blows it still takes
	int                   get_morale() const;
	int                   get_morale_without_spells() const;
	int                   get_new_poison() const;
	t_combat_path_finder& get_path_finder(bool ignores_targets) const;
	bool                  get_plague_checked() const;
	bool                  get_poison_checked() const;
	t_map_point_3d        get_position_in_tower(t_stationary_combat_object* tower) const;
	t_combat_cursor_mode  get_preferred_action() const;
	// Retail bug: get_edge_distance has divided by 16 already, so the distance is much too small
	// and never reaches the 20 or 40 cells from which on a shot does less. The computer player
	// groups the points that it can aim at by this factor, and for a human player it only must not
	// be 0. The damage has the right one.
	int    get_range_factor(t_map_point_2d const& target) const;
	int    get_ranged_damage(t_combat_creature const& target, int damage_taken, int previous_damage) const;
	int    get_remaining_hitpoints() const;
	double get_retaliation_weight_reduction(bool ranged) const;
	t_counted_ptr<t_spell_effect_window> get_spell_animation() const;
	int                                  get_spell_chance(t_combat_creature const& target, t_spell spell) const;
	int                                  get_spell_damage(t_combat_creature const& target, t_spell spell) const;
	int                                  get_spell_damage(t_combat_creature const& target, t_spell spell, int power) const;
	int                                  get_spell_damage(t_combat_creature const& target, t_spell spell,
	                                                      t_abstract_grail_data_source const& grail_data) const;
	int                         get_stoning_chance(t_combat_creature const& target) const;
	int                         get_tactics_defense_bonus() const;
	int                         get_tactics_move_bonus() const;
	int                         get_tactics_offense_bonus() const;
	int                         get_tactics_speed_bonus() const;
	t_threat_footprint const&   get_threat_footprint() const;
	double                      get_threat_type_weight(bool ranged) const;
	int                         get_total_damage_high(t_attackable_object const& target, bool ranged, int distance,
	                                                  t_wall_bonus wall_bonus) const;
	int                         get_total_damage_low(t_attackable_object const& target, bool ranged, int distance,
	                                                 t_wall_bonus wall_bonus) const;
	t_stationary_combat_object* get_tower() const; // on which the creature stands
	t_direction                 get_wait_direction(t_direction direction) const;
	t_direction                 get_wait_direction(t_direction direction, t_map_point_2d const& position) const;
	bool                        got_bad_luck() const;
	bool                        got_bad_morale() const;
	bool                        got_good_luck() const;
	bool                        got_good_morale() const;
	bool                        has_area_effect_attack() const;
	bool                        has_damage_spells() const;
	bool                        has_leeched() const;
	bool                        has_magic_mirror() const;
	bool                        has_missile_spells() const;
	bool                        has_nonmissile_damage_spells() const;
	bool                        has_regenerated() const;
	int                         heal(int amount); // returns how much of it was needed
	bool                           interferes(t_map_point_2d const& center, int angle, t_combat_creature const& target,
	                                          t_map_point_2d const& target_position) const;
	bool                           interferes(t_combat_creature const& target) const;
	bool                           is_busy() const;
	bool                           is_flying() const;
	bool                           is_incapacitated() const;
	bool                           is_ranged() const;
	bool                           is_selected() const;
	bool                           is_waiting() const;
	void                           kill(int count);
	void                           kill_permanently(int count, t_combat_action_message const& message);
	bool                           moves_before(t_combat_creature const& other, bool last_controller) const;
	void                           place_in_tower();
	void                           place_in_tower(t_map_point_2d const& position);
	void                           pre_action_flinch(t_combat_action_message const& message);
	t_counted_ptr<t_playing_sound> play_sound(t_combat_actor_action_id action, bool loop) const;
	void                           process_new_turn();
	double                         project_interference_bonus(int damage) const;
	int                            project_ranged_damage(t_combat_creature const& target, int& retaliation_damage,
	                                                     t_combat_creature const*& retaliation_target) const;
	void refresh_label_position(bool avoids_others);
	void remove_bodies(int count);
	void remove_from_map();
	void remove_from_tower();
	void remove_martyr_client(t_counted_ptr<t_combat_creature> client);
	void resurrect(int hit_points, bool show);
	bool robe_blocked_damage() const;
	void set_ability(t_creature_ability ability, bool enabled);
	void set_active_shadow(bool enabled);
	void set_animation(t_counted_idle_processor* animation);
	void set_animation(t_combat_actor_action_id action);
	void set_animation(t_combat_actor_action_id action, t_combat_action_message const& message);
	void set_animation(t_combat_actor_action_id action, t_direction direction);
	void                           set_animation(t_combat_actor_action_id action, t_handler_1<t_combat_creature&> handler,
	                                             t_combat_action_message const& message);
	void                           set_animation(t_combat_actor_action_id action, t_direction direction,
	                                             t_combat_action_message const& message);
	void                           set_animation(t_combat_actor_action_id action, t_direction direction,
	                                             t_handler_1<t_combat_creature&> handler);
	void                           set_animation(t_combat_actor_action_id action, t_direction direction,
	                                             t_handler_1<t_combat_creature&> handler, t_combat_action_message const& message);
	void set_binding(t_combat_creature& target, t_combat_action_message const& message);
	void set_block_chance(int chance);
	void set_blocking(bool blocking);
	void set_cheating(t_cheating_state state);
	void set_default_spell(t_spell spell);
	void set_defending(bool defending);
	void set_guardian_robe(int charges);
	void set_influence();
	void set_label(t_combat_label* label);
	void set_leeched(bool leeched);
	void set_magic_leech_client(t_counted_ptr<t_combat_creature> client);
	void set_martyr_protector(t_counted_ptr<t_combat_creature> protector);
	void set_melee_action(t_counted_ptr<t_combat_ai_melee_action> action);
	void set_normal_alpha(int alpha);
	void set_number(int number);
	void set_plague_checked(bool checked);
	void set_poison_checked(bool checked);
	void set_preferred_action(t_combat_cursor_mode action);
	void set_regenerated(bool regenerated);
	void set_retaliated(bool retaliated);
	void set_retaliation_weight_reduction(bool ranged, double reduction);
	void set_selected(bool selected);
	void set_selection_shadow(bool enabled);
	void set_spell_animation(t_counted_ptr<t_spell_effect_window> window);
	void set_underlay(bool underlay);
	void set_wait_animation();
	void set_waiting(bool waiting);
	bool show_morale_animation();
	void show_resurrection(t_combat_action_message const& message);
	void update_retaliation(int time);
	void use_guardian_angel();

private:

	void         add_influence(t_combat_creature* target, t_creature_influence_bonus const& bonus);
	void         begin_rebirth();
	void         clear_spells(t_town_type alignment, t_combat_action_message const& message);
	// Whether the spell would be active with one spell more and one less.
	bool         consider_active(t_spell spell, t_spell added, t_spell removed) const;
	virtual void do_update_original_army(t_creature_array** armies);
	int          get_damage_done_limit(bool ranged) const;
	int          get_damage_taken_limit(bool ranged) const;
	void         increase_permanent_death_count(int count);
	void         increase_spell_points(int amount);
	void         initialize();
	void         place_in_tower(t_stationary_combat_object* tower);
	void         resolve_damage();
	void         set_sounds();
	void         show_angels(t_window* window, int count);
	void         transfer_spells(t_creature_stack* stack);

	t_counted_ptr<t_abstract_combat_object> m_active_shadow;
	t_cached_ptr<t_animation>               m_active_spell_animation;
	t_counted_ptr<t_animated_window>        m_active_spell_window;
	t_spell_list                            m_active_spells;
	t_owned_ptr<t_combat_creature_ai_data>  m_ai_data;
	t_counted_ptr<t_combat_ai_melee_action> m_ai_melee_action;
	double                                  m_ai_retaliation_weight_reduction[k_attack_type_count];
	int                                     m_added_movement;
	int                                     m_artifact_spell_cost; // a percentage, the least of the influences
	t_battlefield&                          m_battlefield;
	int                                     m_unused_values[2]; // read and saved, but nothing sets or asks for them
	bool                                    m_blocking;
	int                                     m_block_chance;
	t_cheating_state                        m_cheating_state;
	unsigned long                           m_battlefield_id; // the random numbers of the combat depend on it
	t_spell                                 m_default_spell;
	bool                                    m_defending;
	int                                     m_defense_bonus;
	float                                   m_defense_factors[k_attack_type_count]; // of the stack when it came
	bool                                    m_got_bad_luck;
	bool                                    m_got_bad_morale;
	bool                                    m_got_good_luck;
	bool                                    m_got_good_morale;
	bool                                    m_has_leeched;
	bool                                    m_has_regenerated;
	bool                                    m_in_water; // or in quicksand
	bool                                    m_influence_set;
	t_influence_list                        m_influences_given;
	t_influence_list                        m_influences_received;
	int                                     m_last_losses; // of the last damage: the guardian angel brings them back
	int                                     m_guardian_robe;
	bool                                    m_abilities[k_ability_count]; // with those that the influence of others gives
	bool                                    m_is_underlay;
	t_counted_ptr<t_combat_label>           m_label;
	int                                     m_luck_bonus;
	t_counted_ptr<t_combat_creature>        m_magic_leech_client;
	int                                     m_magic_resistance_bonus;
	t_combat_creature_list                  m_martyr_clients;
	t_counted_ptr<t_combat_creature>        m_martyr_protector;
	int                                     m_morale; // of the stack and its army when the creature came
	int                                     m_morale_bonus;
	int                                     m_morale_roll; // 0 to 9: good morale if the morale is higher
	bool                                    m_morale_shown;
	int                                     m_movement_bonus;
	bool                                    m_new_damage_is_permanent;
	int                                     m_new_poison;
	t_counted_const_ptr<t_combat_creature>  m_new_poison_attacker;
	int                                     m_normal_alpha;
	bool                                    m_own_abilities[k_ability_count]; // without the influence of others
	int                                     m_offense_bonus;
	bool                                    m_plague_checked;
	bool                                    m_poison_checked;
	t_combat_cursor_mode                    m_preferred_action;
	int                                     m_retaliation_time;
	bool                                    m_robe_blocked_damage;
	bool                                    m_selected;
	t_counted_ptr<t_abstract_combat_object> m_selection_shadow;
	t_cached_ptr<t_sound>                   m_sounds[k_combat_actor_action_count];
	t_counted_ptr<t_spell_effect_window>    m_spell_animation;
	int                                     m_speed_bonus;
	int                                     m_terrain_bonus; // of the defense, 25 in the brush of the native terrain
	bool                                    m_waiting;
}; // SIZE(t_combat_creature, 0xc24)

inline void t_combat_creature::add_movement(int amount)
{
	m_added_movement += amount;
}

inline void t_combat_creature::apply_damage(bool show)
{
	apply_damage(m_battlefield, show);
}

inline void t_combat_creature::change_morale(int amount)
{
	m_morale += amount;
}

inline void t_combat_creature::expend_shot()
{
	if (!has_ability(k_ability_unlimited_shots))
		m_shots--;
}

inline t_spell_list const& t_combat_creature::get_active_spells() const
{
	return m_active_spells;
}

inline t_combat_creature_ai_data& t_combat_creature::get_ai_data() const
{
	return *m_ai_data;
}

// Evidence: the debug build has this function and its member in t_abstract_combat_object.
inline long t_combat_creature::get_battlefield_id() const
{
	return m_battlefield_id;
}

inline t_battlefield& t_combat_creature::get_battlefield() const
{
	return m_battlefield;
}

inline int t_combat_creature::get_edge_distance(t_combat_object_base const& object) const
{
	return get_edge_distance(object, get_cell_position());
}

inline int t_combat_creature::get_effect_duration(t_spell spell) const
{
	return m_spell_effects[spell].duration;
}

inline t_counted_ptr<t_combat_creature> t_combat_creature::get_magic_leech_client() const
{
	return m_magic_leech_client;
}

inline t_counted_ptr<t_combat_creature> t_combat_creature::get_martyr_protector() const
{
	return m_martyr_protector;
}

inline t_counted_ptr<t_combat_ai_melee_action> t_combat_creature::get_melee_action() const
{
	return m_ai_melee_action;
}

inline int t_combat_creature::get_guardian_robe() const
{
	return m_guardian_robe;
}

inline bool t_combat_creature::get_plague_checked() const
{
	return m_plague_checked;
}

inline bool t_combat_creature::get_poison_checked() const
{
	return m_poison_checked;
}

inline t_combat_cursor_mode t_combat_creature::get_preferred_action() const
{
	return m_preferred_action;
}

inline int t_combat_creature::get_range_factor(t_map_point_2d const& target) const
{
	int distance = get_edge_distance(target) >> k_subcell_shift;

	return get_range_effect(distance, false);
}

inline double t_combat_creature::get_retaliation_weight_reduction(bool ranged) const
{
	return m_ai_retaliation_weight_reduction[ranged];
}

inline t_counted_ptr<t_spell_effect_window> t_combat_creature::get_spell_animation() const
{
	return m_spell_animation;
}

inline int t_combat_creature::get_spell_damage(t_combat_creature const& target, t_spell spell,
	                                                      t_abstract_grail_data_source const& grail_data) const
{
	int power = get_spell_power(spell, grail_data, k_whole_stack);

	return get_spell_damage(target, spell, power);
}

inline t_direction t_combat_creature::get_wait_direction(t_direction direction) const
{
	return get_wait_direction(direction, get_cell_position());
}

inline bool t_combat_creature::got_bad_luck() const
{
	return m_got_bad_luck;
}

inline bool t_combat_creature::got_good_luck() const
{
	return m_got_good_luck;
}

inline bool t_combat_creature::has_leeched() const
{
	return m_has_leeched;
}

inline bool t_combat_creature::has_magic_mirror() const
{
	return has_ability(k_ability_magic_mirror) || is_active(k_spell_magic_mirror);
}

inline bool t_combat_creature::has_regenerated() const
{
	return m_has_regenerated;
}

inline int t_combat_creature::heal(int amount)
{
	if (amount > m_wounds)
		amount = m_wounds;
	m_wounds -= amount;
	return amount;
}

inline bool t_combat_creature::is_flying() const
{
	if (is_active(k_spell_bind_flyer))
		return false;
	return has_ability(k_ability_flying) || is_active(k_spell_flight);
}

inline bool t_combat_creature::is_selected() const
{
	return m_selected;
}

inline bool t_combat_creature::is_waiting() const
{
	return m_waiting;
}

inline void t_combat_creature::remove_bodies(int count)
{
	m_permanent_deaths += count;
}

inline bool t_combat_creature::robe_blocked_damage() const
{
	return m_robe_blocked_damage;
}

inline void t_combat_creature::set_ability(t_creature_ability ability, bool enabled)
{
	m_abilities[ability] = enabled;
	m_own_abilities[ability] = enabled;
}

inline void t_combat_creature::set_animation(t_counted_idle_processor* animation)
{
	t_combat_actor::set_animation(animation);
}

inline void t_combat_creature::set_animation(t_combat_actor_action_id action)
{
	set_animation(action, m_current_direction);
}

inline void t_combat_creature::set_animation(t_combat_actor_action_id action, t_combat_action_message const& message)
{
	set_animation(action, m_current_direction, message);
}

inline void t_combat_creature::set_animation(t_combat_actor_action_id action, t_handler_1<t_combat_creature&> handler,
	                                             t_combat_action_message const& message)
{
	set_animation(action, m_current_direction, handler, message);
}

inline void t_combat_creature::set_block_chance(int chance)
{
	m_block_chance = chance;
}

inline void t_combat_creature::set_blocking(bool blocking)
{
	m_blocking = blocking;
}

inline void t_combat_creature::set_cheating(t_cheating_state state)
{
	m_cheating_state = state;
	if (state != k_cheating_none && m_shots < 10)
		m_shots = 10;
}

inline void t_combat_creature::set_default_spell(t_spell spell)
{
	m_default_spell = spell;
	m_preferred_action = k_combat_cursor_mode_spell;
}

inline void t_combat_creature::set_defending(bool defending)
{
	m_defending = defending;
}

inline void t_combat_creature::set_guardian_robe(int charges)
{
	m_guardian_robe = charges;
}

inline void t_combat_creature::set_leeched(bool leeched)
{
	m_has_leeched = leeched;
}

inline void t_combat_creature::set_magic_leech_client(t_counted_ptr<t_combat_creature> client)
{
	m_magic_leech_client = client;
}

inline void t_combat_creature::set_melee_action(t_counted_ptr<t_combat_ai_melee_action> action)
{
	m_ai_melee_action = action;
}

inline void t_combat_creature::set_normal_alpha(int alpha)
{
	m_normal_alpha = alpha;
}

inline void t_combat_creature::set_number(int number)
{
	m_number = number;
}

inline void t_combat_creature::set_plague_checked(bool checked)
{
	m_plague_checked = checked;
}

inline void t_combat_creature::set_poison_checked(bool checked)
{
	m_poison_checked = checked;
}

inline void t_combat_creature::set_preferred_action(t_combat_cursor_mode action)
{
	m_preferred_action = action;
}

inline void t_combat_creature::set_regenerated(bool regenerated)
{
	m_has_regenerated = regenerated;
}

inline void t_combat_creature::set_retaliation_weight_reduction(bool ranged, double reduction)
{
	m_ai_retaliation_weight_reduction[ranged] = reduction;
}

inline void t_combat_creature::set_selected(bool selected)
{
	m_selected = selected;
}

inline void t_combat_creature::set_spell_animation(t_counted_ptr<t_spell_effect_window> window)
{
	m_spell_animation = window;
	change_active_spell_effect();
}

inline void t_combat_creature::set_waiting(bool waiting)
{
	m_waiting = waiting;
}

inline bool t_combat_creature::consider_active(t_spell spell, t_spell added, t_spell removed) const
{
	return added == spell || (is_active(spell) && removed != spell);
}

inline void t_combat_creature::get_interfere_with_list(t_combat_creature_list& result) const
{
	get_interfere_with_list(result, get_cell_position(), get_current_direction());
}

inline void t_combat_creature::get_interfered_by_list(t_combat_creature_list& result) const
{
	get_interfered_by_list(result, get_cell_position());
}

// What the effects are worth to a side.
double get_total_weight(t_combat_creature::t_effect_map const& effects, bool defender);

// What the computer player knows about a creature until something changes.
//
// Evidence: clear (0x005eaea0) and the functions that fill the values. The names are ours, in
// the order of the alphabet: most of them follow the function that keeps its result here.
// t_ai_combat_data_cache reads the three approximate numbers (0x0050c450 to 0x0050c4b0),
// nudge_creatures (0x005e54b0) sets the flag 0x18. In both builds the pointers to the path finders
// come behind those of t_combat_creature: the class is defined first.
struct t_combat_creature_ai_data
{
	t_combat_creature_ai_data();

	void clear();

	t_combat_creature*                closest_melee_target;
	bool                              closest_melee_target_is_valid;
	int                               damage_done_limits[k_attack_type_count]; // below 0 until it is asked for, as below
	int                               damage_taken_limits[k_attack_type_count];
	bool                              is_nudged; // a friend asks it to make room
	int                               approximate_losses;
	int                               approximate_first_casualty_time;
	int                               approximate_lifespan;
	double                            melee_value_per_hit;
	t_owned_ptr<t_combat_path_finder> path_finders[2]; // by the bool `ignores_targets`
	double                            ranged_value_per_hit;
	double                            spellcasting_value_per_hit;
	double                            tactics_value_per_hit;
	double                            threat_type_weights[k_attack_type_count];
	double                            value_per_hit;
};

#endif
