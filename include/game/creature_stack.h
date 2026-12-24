// One of the up to seven stacks of an army: creatures of one kind, or a hero.
//
// Evidence: as for abstract_creature.h. Members that nothing matched so far uses are not described.
#ifndef CREATURE_STACK_H
#define CREATURE_STACK_H

#include <streambuf>
#include <string>

#include "abstract_creature.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "stat_type.h"

class t_adventure_map;
class t_artifact_list;
class t_combat_actor_model;
class t_creature;
class t_creature_array;
class t_material_array;
class t_player;
class t_sound;
class t_town;

enum t_adv_actor_action_id;
enum t_missile_type;

class t_creature_stack : public t_counted_object, public t_abstract_creature
{
public:
	t_creature_stack();
	virtual ~t_creature_stack();

	virtual bool                                       add(t_artifact const& artifact, bool unknown);
	virtual bool                                       add_to_backpack(t_artifact const& artifact, int index);
	virtual float                                      ai_value() const;
	virtual float                                      ai_value(t_creature_array const* army) const;
	virtual float                                      ai_get_average_defense() const;
	virtual int                                        ai_get_total_defense() const;
	virtual int                                        ai_get_total_defense(bool ranged) const;
	virtual int                                        ai_get_total_offense(bool ranged) const;
	virtual int                                        ai_get_total_offense() const;
	virtual void                                       ai_start_turn();
	virtual bool                                       can_add(t_creature_type type) const;
	virtual bool                                       can_add(t_creature_stack const& stack) const;
	virtual bool                                       can_cast(t_spell spell) const;
	virtual t_counted_ptr<t_creature_stack>            clone() const;
	virtual int                                        compute_scouting_range() const;
	virtual t_town_type                                get_alignment() const;
	virtual void                                       unknown_3c() const;
	virtual t_skill_mastery                            get_anti_stealth_level() const;
	virtual int                                        get_army_move_bonus(bool at_sea) const;
	virtual int                                        get_army_move_cost(t_terrain_type terrain) const;
	virtual float                                      get_army_move_multiplier(bool at_sea) const;
	virtual std::string                                get_army_name() const;
	virtual t_artifact const&                          get_artifact(t_artifact_slot slot) const;
	virtual int                                        get_backpack_count() const;
	virtual t_artifact const&                          get_backpack_slot(int index) const;
	virtual t_cached_ptr<t_combat_actor_model>         get_combat_model(double scale) const;
	virtual int                                        get_combat_movement() const;
	virtual t_creature const*                          get_const_creature() const;
	virtual t_hero const*                              get_const_hero() const;
	virtual t_creature_type                            get_creature_type() const;
	virtual int                                        get_damage_high() const;
	virtual int                                        get_damage_low() const;
	virtual float                                      get_defense(bool ranged, t_creature_array const& army) const;
	virtual float                                      get_defense_basic(bool ranged) const;
	virtual float                                      get_defense_bonus(bool ranged) const;
	virtual float                                      get_defense_reduction(bool ranged) const;
	virtual int                                        get_experience_value(int level) const;
	virtual int                                        get_hit_points() const;
	virtual void                                       get_income(int days, t_material_array& result) const;
	virtual int                                        get_leadership_luck_bonus() const;
	virtual int                                        get_leadership_morale_bonus() const;
	virtual int                                        get_luck() const;
	virtual int                                        get_magic_resistance(t_player const* player, t_spell spell) const;
	virtual int                                        get_maximum_spell_points() const;
	virtual int                                        get_morale() const;
	virtual int                                        get_morale(t_creature_array const& army) const;
	virtual int                                        get_move_cost(t_terrain_type terrain) const;
	virtual float                                      get_offense(bool ranged) const;
	virtual float                                      get_offense(bool ranged, t_creature_array const& army) const;
	virtual std::string                                get_right_click_text() const;
	virtual int                                        get_speed() const;
	virtual int                                        get_speed(t_creature_array const& army) const;
	virtual t_skill_mastery                            get_stealth_level() const;
	virtual t_missile_type                             get_missile_type() const;
	virtual std::string                                get_name(bool capitalize, int count) const;
	virtual int                                        get_number() const;
	virtual t_cached_ptr<t_bitmap_layer>               get_portrait(int size, bool living) const;
	virtual int                                        get_shots() const;
	virtual t_skill_mastery                            get_skill(t_skill_type skill) const;
	virtual int                                        get_stoning_chance() const;
	virtual t_cached_ptr<t_sound>                      get_sound(t_adv_actor_action_id action);
	virtual int                                        get_spell_cost(t_spell spell) const;
	virtual int                                        get_spell_points() const;
	virtual int                                        get_spell_power(t_spell spell, t_abstract_grail_data_source const& grail_data,
	                                                           int base) const;
	virtual int                                        get_tactics_defense_bonus(bool ranged) const;
	virtual int                                        get_tactics_move_bonus(bool ranged) const;
	virtual int                                        get_tactics_offense_bonus(bool ranged) const;
	virtual int                                        get_tactics_speed_bonus(bool ranged) const;
	virtual int                                        get_wounds() const;
	virtual bool                                       has_ability(t_creature_ability ability) const;
	virtual bool                                       is_active() const;
	virtual bool                                       is_dead() const;
	virtual bool                                       is_undead() const;
	virtual bool                                       is_spell_active(t_spell spell) const;
	virtual bool                                       knows_spell(t_spell spell) const;
	virtual void                                       learn_spells(t_town const* town);
	virtual void                                       on_begin_turn(t_player* player, t_creature_array* army);
	virtual void                                       on_end_turn(t_player* player, t_creature_array* army);
	virtual bool                                       preplacement(t_adventure_map& map, int player_number, t_player* player);
	virtual void                                       process_new_day(t_player* player, bool in_town, t_creature_array* army, int day);
	virtual bool                                       read(std::streambuf& stream);
	virtual bool                                       read_from_map(std::streambuf& stream);
	virtual void                                       read_postplacement(t_adventure_map& map);
	virtual void                                       redistribute_artifacts(t_creature_array& army, t_artifact_list& artifacts);
	virtual void                                       remove(int count);
	virtual t_artifact                                 remove_backpack(int index);
	virtual bool                                       set_spell(t_spell spell, bool active);
	virtual bool                                       write(std::streambuf& stream) const;

	void add_bonus(t_stat_type stat, int amount)
	{
		m_bonuses[stat] += amount;
	}
	void add_temp_bonus(t_stat_type stat, int amount);

	t_creature* get_creature() // 0 for heroes
	{
		return const_cast<t_creature*>(get_const_creature());
	}
	t_creature const* get_creature() const
	{
		return get_const_creature();
	}

protected:
	virtual int                                        get_luck_bonus(t_hero const& hero) const;
	virtual int                                        get_morale_bonus(t_hero const& hero) const;

private:
	int  m_bonuses[k_stat_count];
	char m_unknown_50[0x24];
};

// A stack that carries more artifacts than it wears.
class t_stack_with_backpack : public t_creature_stack
{
};

#endif
