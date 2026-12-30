// One of the up to seven stacks of an army: creatures of one kind, or a hero.
#ifndef CREATURE_STACK_H
#define CREATURE_STACK_H

#include <bitset>
#include <streambuf>
#include <string>
#include <vector>

#include "fixed_ints.h"
#include "abstract_creature.h"
#include "adv_object_type.h"
#include "artifact.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "stat_type.h"

class t_adv_actor_model;
class t_adventure_map;
class t_combat_actor_model;
class t_creature;
class t_creature_array;
class t_material_array;
class t_player;
class t_sound;
class t_town;

enum t_adv_actor_action_id : i32;
enum t_missile_type : i32;

// A bonus that lasts until the next combat is over, and the place that gave it.
struct t_temporary_bonus
{
	t_stat_type                 stat;
	i32                         amount;
	t_qualified_adv_object_type source;
};

// A bonus that lasts for some days.
struct t_timed_bonus : public t_temporary_bonus
{
	i32 time;
};

i32 const k_basic_terrain_cost = 100; // of a step of an army on grass, on a dirt road or at sea

i32 get_terrain_cost(t_terrain_type terrain); // of a step of an army

i32 const k_front_of_backpack = 32000; // a place for add_to_backpack: what lies behind the end goes to the front

class t_creature_stack : public t_counted_object, public t_abstract_creature
{
public:
	t_creature_stack();
	virtual ~t_creature_stack();

	virtual bool                                       add(t_artifact const& artifact, bool equip_it);
	virtual bool                                       add_to_backpack(t_artifact const& artifact, i32 index);
	virtual float                                      ai_value() const;
	virtual float                                      ai_value(t_creature_array const* army) const;
	virtual float                                      ai_get_average_defense() const;
	virtual i32                                        ai_get_total_defense() const;
	virtual i32                                        ai_get_total_defense(bool ranged) const;
	virtual i32                                        ai_get_total_offense(bool ranged) const;
	virtual i32                                        ai_get_total_offense() const;
	virtual void                                       ai_start_turn()
	{
	}
	virtual bool                                       can_add(t_creature_type type) const;
	virtual bool                                       can_add(t_creature_stack const& stack) const;
	virtual bool                                       can_cast(t_spell spell) const;
	virtual t_counted_ptr<t_creature_stack>            clone() const;
	virtual i32                                        compute_scouting_range() const;
	virtual t_town_type                                get_alignment() const;
	virtual t_cached_ptr<t_adv_actor_model>            get_adv_model() const;
	virtual t_skill_mastery                            get_anti_stealth_level() const;
	virtual i32                                        get_army_move_bonus(bool at_sea) const;
	virtual i32                                        get_army_move_cost(t_terrain_type terrain) const;
	virtual float                                      get_army_move_multiplier(bool at_sea) const;
	virtual std::string                                get_army_name() const;
	virtual t_artifact const&                          get_artifact(t_artifact_slot slot) const;
	virtual i32                                        get_backpack_count() const;
	virtual t_artifact const&                          get_backpack_slot(i32 index) const;
	virtual t_cached_ptr<t_combat_actor_model>         get_combat_model(double scale) const;
	virtual i32                                        get_combat_movement() const;
	virtual t_creature const*                          get_const_creature() const;
	virtual t_hero const*                              get_const_hero() const;
	virtual t_creature_type                            get_creature_type() const;
	virtual i32                                        get_damage_high() const;
	virtual i32                                        get_damage_low() const;
	virtual float                                      get_defense(bool ranged, t_creature_array const& army) const;
	virtual float                                      get_defense_basic(bool ranged) const;
	virtual float                                      get_defense_bonus(bool ranged) const;
	virtual float                                      get_defense_reduction(bool ranged) const;
	virtual i32                                        get_experience_value(i32 count) const;
	virtual i32                                        get_hit_points() const;
	virtual void                                       get_income(i32 day, t_material_array& result) const;
	virtual i32                                        get_leadership_luck_bonus() const;
	virtual i32                                        get_leadership_morale_bonus() const;
	virtual i32                                        get_luck() const;
	virtual i32                                        get_magic_resistance(i32 percentage, t_spell spell) const;
	virtual i32                                        get_maximum_spell_points() const;
	virtual i32                                        get_morale() const;
	virtual i32                                        get_morale(t_creature_array const& army) const;
	virtual i32                                        get_move_cost(t_terrain_type terrain) const;
	virtual float                                      get_offense(bool ranged) const;
	virtual float                                      get_offense(bool ranged, t_creature_array const& army) const;
	virtual std::string                                get_right_click_text() const;
	virtual i32                                        get_speed() const;
	virtual i32                                        get_speed(t_creature_array const& army) const;
	virtual t_skill_mastery                            get_stealth_level() const;
	virtual t_missile_type                             get_missile_type() const;
	virtual std::string                                get_name(bool with_article, i32 count = k_whole_stack) const;
	virtual i32                                        get_number() const;
	virtual t_cached_ptr<t_bitmap_layer>               get_portrait(i32 size, bool as_living) const;
	virtual i32                                        get_shots() const;
	virtual t_skill_mastery                            get_skill(t_skill_type skill) const;
	virtual i32                                        get_stoning_chance() const; // of 1000
	virtual t_cached_ptr<t_sound>                      get_sound(t_adv_actor_action_id action);
	virtual i32                                        get_spell_cost(t_spell spell) const;
	virtual i32                                        get_spell_points() const;
	virtual i32                                        get_spell_power(t_spell spell, t_abstract_grail_data_source const& grail_data,
	                                                           i32 number) const;
	virtual i32                                        get_tactics_defense_bonus(bool at_sea) const;
	virtual i32                                        get_tactics_move_bonus(bool at_sea) const;
	virtual i32                                        get_tactics_offense_bonus(bool at_sea) const;
	virtual i32                                        get_tactics_speed_bonus(bool at_sea) const;
	virtual i32                                        get_wounds() const;
	virtual bool                                       has_ability(t_creature_ability ability) const;
	virtual bool                                       is_active() const;
	virtual bool                                       is_dead() const;
	virtual bool                                       is_undead() const;
	virtual bool                                       is_spell_active(t_spell spell) const;
	virtual bool                                       knows_spell(t_spell spell) const;
	virtual void                                       learn_spells(t_town const* town);
	virtual void                                       on_begin_turn(t_player* player, t_creature_array* army);
	virtual void                                       on_end_turn(t_player* player, t_creature_array* army);
	virtual bool                                       preplacement(t_adventure_map& map, i32 pass, t_player* player);
	virtual void                                       process_new_day(t_player* player, bool creatures_grow, t_creature_array* army,
                                                                    i32 day);
	virtual bool                                       read(std::streambuf& stream);
	virtual bool                                       read_from_map(std::streambuf& stream);
	virtual void                                       read_postplacement(t_adventure_map& map);
	virtual void                                       redistribute_artifacts(t_creature_array& army, t_artifact_list& artifacts);
	virtual void                                       remove(i32 count);
	virtual t_artifact                                 remove_backpack(i32 index);
	virtual bool                                       set_spell(t_spell spell, bool active);
	virtual bool                                       write(std::streambuf& stream) const;

	// For good.
	void add_bonus(t_stat_type stat, i32 amount)
	{
		m_bonuses[stat] += amount;
	}
	// Until the end of the next combat.
	void add_bonus(t_stat_type stat, i32 amount, t_qualified_adv_object_type const& source);
	void add_temp_bonus(t_stat_type stat, i32 amount);
	// Returns false if the place already gave this bonus for as long a time or longer.
	bool add_timed_bonus(t_stat_type stat, i32 amount, t_qualified_adv_object_type const& source, i32 time);
	void clear_temporary_bonuses();
	void copy_bonuses(t_creature_stack const& other);
	i32  get_bonus(t_stat_type stat) const;
	std::vector<t_temporary_bonus> const& get_bonus_array() const;
	i32  get_bonus_time(t_qualified_adv_object_type const& source) const; // 0 without a bonus from there
	bool has_temporary_bonus(t_qualified_adv_object_type const& source) const;
	bool has_timed_bonus(t_qualified_adv_object_type const& source) const;

	i32 get_luck(t_creature_array const& army) const;

	void change_raw_adventure_movement(float amount)
	{
		m_raw_adventure_movement_left += amount;
		if (m_raw_adventure_movement_left < 0.0)
			m_raw_adventure_movement_left = 0;
	}
	float get_adventure_movement_modifier(float bonus, float multiplier, float hero_movement) const;
	i32   get_raw_adventure_movement() const; // for a whole day
	float get_raw_adventure_movement_left() const
	{
		return m_raw_adventure_movement_left;
	}
	void set_raw_adventure_movement(float movement)
	{
		m_raw_adventure_movement_left = movement;
	}

	t_creature* get_creature() // NULL for heroes
	{
		return const_cast<t_creature*>(get_const_creature());
	}
	t_creature const* get_creature() const
	{
		return get_const_creature();
	}

protected:
	virtual i32                                        get_luck_bonus(t_hero const& hero) const;
	virtual i32                                        get_morale_bonus(t_hero const& hero) const;

	i32                            m_bonuses[k_stat_type_count]; // the sums of all bonuses
	std::vector<t_temporary_bonus> m_temporary_bonuses;
	std::vector<t_timed_bonus>     m_timed_bonuses;
	float                          m_raw_adventure_movement_left;
};

// A stack that carries more artifacts than it wears.
class t_stack_with_backpack : public t_creature_stack
{
public:
	virtual bool            add(t_artifact const& artifact, bool equip_it);
	virtual bool            add_to_backpack(t_artifact const& artifact, i32 index);
	virtual i32             get_army_move_cost(t_terrain_type terrain) const;
	virtual i32             get_backpack_count() const
	{
		return m_backpack.size();
	}
	virtual t_artifact const& get_backpack_slot(i32 index) const
	{
		return m_backpack[index];
	}
	virtual bool            is_spell_active(t_spell spell) const;
	virtual void            on_begin_turn(t_player* player, t_creature_array* army);
	virtual void            on_end_turn(t_player* player, t_creature_array* army);
	virtual bool            read_from_map(std::streambuf& stream) = 0;
	virtual void            redistribute_artifacts(t_creature_array& army, t_artifact_list& artifacts);
	virtual t_artifact      remove_backpack(i32 index);
	virtual bool            set_spell(t_spell spell, bool active);

protected:
	bool has_terrain_mastery(t_terrain_type terrain) const;
	bool read_header(std::streambuf& stream, i32& version);
	bool write_header(std::streambuf& stream) const;

	t_artifact_list            m_backpack;
	std::bitset<k_spell_count> m_active_spells;
};

#endif
