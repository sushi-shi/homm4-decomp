// A creature or a hero in combat without its place on the battlefield: the rules look at this part,
// and the calculation of a combat that nobody watches needs no more.
#ifndef ABSTRACT_COMBAT_CREATURE_H
#define ABSTRACT_COMBAT_CREATURE_H

#include <functional>
#include <map>
#include <streambuf>
#include <string>

#include "fixed_ints.h"
#include "abstract_creature.h"
#include "abstract_target.h"
#include "artifact_spell_immunity.h"
#include "spell.h"

class t_artifact;
class t_artifact_list;
class t_combat_action_message;
class t_creature_array;
class t_creature_stack;

enum t_spell_source : i32
{
	k_spell_source_cast,
	k_spell_source_artifact, // check_artifacts gives it
	k_spell_source_influence, // of another creature that is near

	k_spell_source_count
};

class t_abstract_combat_creature : virtual public t_abstract_target, public t_abstract_creature
{
public:
	typedef std::map<t_spell, t_artifact_spell_immunity> t_immunity_map;

	// A spell that works on the creature.
	struct t_spell_effect
	{
		t_spell_effect(); // stands in combat_creature.cpp

		bool        is_active;
		i8 duration; // in turns; 0 if the spell does not end
		i32         power;
		bool        sources[k_spell_source_count];
	};

	// `place` is that in the original army, t_creature_array::k_no_slot for summoned creatures.
	// `magic_dampener` is what the building of that name adds to the resistance, in percent.
	t_abstract_combat_creature(t_creature_stack* stack, i32 place, bool defender, i32 magic_dampener);

	virtual bool              belongs_to(bool defender) const;
	virtual bool              controlled_by(bool defender) const;
	virtual bool              is_active(t_spell spell) const
	{
		return m_spell_effects[spell].is_active;
	}

	virtual float             get_defense_basic(bool ranged) const;
	virtual float             get_defense_bonus(bool ranged) const;

	virtual bool                         can_cast(t_spell spell) const;
	virtual t_town_type                  get_alignment() const;
	virtual t_artifact const&            get_artifact(t_artifact_slot slot) const;
	virtual i32                          get_backpack_count() const;
	virtual t_artifact const&            get_backpack_slot(i32 index) const;
	virtual i32                          get_combat_movement() const;
	virtual t_hero const*                get_const_hero() const;
	virtual t_creature_type              get_creature_type() const;
	virtual i32                          get_damage_high() const;
	virtual i32                          get_damage_low() const;
	virtual float                        get_defense_reduction(bool ranged) const;
	virtual i32                          get_experience_value(i32 count) const;
	virtual i32                          get_hit_points() const;
	virtual i32                          get_luck() const;
	virtual i32                          get_maximum_spell_points() const;
	virtual std::string                  get_name(bool with_article, i32 count = k_whole_stack) const;
	virtual i32                          get_number() const;
	virtual float                        get_offense(bool ranged) const;
	virtual t_cached_ptr<t_bitmap_layer> get_portrait(i32 size, bool as_living) const;
	virtual i32                          get_shots() const;
	virtual t_skill_mastery              get_skill(t_skill_type skill) const;
	virtual i32                          get_speed() const;
	virtual i32                          get_spell_cost(t_spell spell) const;
	virtual i32                          get_spell_points() const;
	virtual i32        get_spell_power(t_spell spell, t_abstract_grail_data_source const& grail_data, i32 number) const;
	virtual bool       has_ability(t_creature_ability ability) const;
	virtual bool       knows_spell(t_spell spell) const;
	virtual t_artifact remove_backpack(i32 index);

	virtual bool                                get_controller() const; // true for the defender
	virtual t_abstract_grail_data_source const& get_grail_data() const = 0;
	virtual i32                                 get_magic_resistance(t_spell spell) const; // k_spell_none for no certain spell
	virtual void set_spell(t_spell spell, t_combat_action_message const& message, i32 power, t_spell_source source) = 0;

	void add_immunity(t_artifact_spell_immunity const& immunity);
	bool can_remove(t_spell spell) const // not if an artifact or another creature gives it
	{
		return !m_spell_effects[spell].sources[k_spell_source_artifact]
		       && !m_spell_effects[spell].sources[k_spell_source_influence];
	}
	bool belongs_to_defender() const
	{
		return m_belongs_to_defender;
	}
	t_creature_stack* get_creature_stack() const;
	i32               get_effect_power(t_spell spell) const
	{
		return m_spell_effects[spell].power;
	}
	i32  get_leadership_luck_bonus() const;
	i32  get_leadership_morale_bonus() const;
	i32  get_original_number() const;
	i32  get_permanent_deaths() const
	{
		return m_permanent_deaths;
	}
	i32  get_salvageable_bodies() const // that can still be brought back to life
	{
		i32 bodies = get_original_number() - get_number() - m_permanent_deaths;

		if (bodies < 0)
			return 0;
		return bodies;
	}
	i32  get_spell_power(t_spell spell, i32 number = k_whole_stack) const;
	bool has_artifact_immunity(t_spell spell, std::string* artifact_name) const;
	bool has_moved() const
	{
		return m_has_moved;
	}
	bool has_retaliated() const
	{
		return m_has_retaliated;
	}
	bool is_friendly(t_abstract_target const& target) const;
	bool is_hostile(t_abstract_target const& target) const;
	bool is_summoned() const
	{
		return m_original_place < 0;
	}
	i32  modify_spell_damage(t_abstract_combat_creature const* caster, i32 damage, t_spell spell) const;
	void record_losses(t_creature_array* losses) const;
	void redistribute_artifacts(t_creature_array** armies, t_artifact_list& artifacts);
	void set_moved(bool moved)
	{
		m_has_moved = moved;
	}
	void set_retaliated(bool retaliated)
	{
		m_has_retaliated = retaliated;
	}
	void set_spell_points(i32 spell_points)
	{
		m_spell_points = spell_points;
	}
	void update_original_army(t_creature_array** armies);

protected:
	t_abstract_combat_creature();

	virtual void do_update_original_army(t_creature_array** armies);

	bool read(std::streambuf& stream);
	bool write(std::streambuf& stream) const;

	bool                            m_belongs_to_defender;
	t_counted_ptr<t_creature_stack> m_creature_stack;
	bool                            m_has_moved;
	bool                            m_has_retaliated;
	i32                             m_magic_resistance; // in percent
	i32                             m_number;
	i32                             m_original_place; // in the army, k_no_slot for summoned creatures
	i32                             m_permanent_deaths;
	i32                             m_shots;
	t_immunity_map                  m_spell_immunities; // of the artifacts of the creature itself
	i32                             m_spell_points;
	t_spell_effect                  m_spell_effects[k_spell_count];
	t_immunity_map                  m_influence_immunities; // of the artifacts of others
};

#endif
