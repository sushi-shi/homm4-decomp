// A creature or a hero in combat without its place on the battlefield: the rules look at this part,
// and the calculation of a combat that nobody watches needs no more.
//
// Evidence: the virtual functions stand in the order of the tables 0x0097065c, 0x0097066c
// and 0x0097067c, with the names of the debug map. The members come from the constructors
// 0x0040c040 and 0x0040c400 and from read (0x0040d2b0), their names from the functions of one line
// behind them. The place of t_abstract_target in front of t_has_defense and the table of virtual
// bases, where it is the second, give the order of the bases.
#ifndef ABSTRACT_COMBAT_CREATURE_H
#define ABSTRACT_COMBAT_CREATURE_H

#include <functional>
#include <map>
#include <streambuf>
#include <string>

#include "abstract_creature.h"
#include "abstract_target.h"
#include "artifact_spell_immunity.h"
#include "spell.h"

class t_artifact;
class t_artifact_list;
class t_combat_action_message;
class t_creature_array;
class t_creature_stack;

enum t_spell_source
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
		signed char duration; // in turns; 0 if the spell does not end
		int         power;
		bool        sources[k_spell_source_count];
	}; // SIZE(t_spell_effect, 0xc)

	// `place` is that in the original army, t_creature_array::k_no_slot for summoned creatures.
	// `magic_dampener` is what the building of that name adds to the resistance, in percent.
	//
	// Evidence: the debug build has the player as the last argument. The game
	// gives get_magic_resistance a number here and in t_hero, and 0x005eb4a0 takes
	// it from the battlefield.
	t_abstract_combat_creature(t_creature_stack* stack, int place, bool defender, int magic_dampener);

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
	virtual int                          get_backpack_count() const;
	virtual t_artifact const&            get_backpack_slot(int index) const;
	virtual int                          get_combat_movement() const;
	virtual t_hero const*                get_const_hero() const;
	virtual t_creature_type              get_creature_type() const;
	virtual int                          get_damage_high() const;
	virtual int                          get_damage_low() const;
	virtual float                        get_defense_reduction(bool ranged) const;
	virtual int                          get_experience_value(int count) const;
	virtual int                          get_hit_points() const;
	virtual int                          get_luck() const;
	virtual int                          get_maximum_spell_points() const;
	virtual std::string                  get_name(bool with_article, int count = k_whole_stack) const;
	virtual int                          get_number() const;
	virtual float                        get_offense(bool ranged) const;
	virtual t_cached_ptr<t_bitmap_layer> get_portrait(int size, bool as_living) const;
	virtual int                          get_shots() const;
	virtual t_skill_mastery              get_skill(t_skill_type skill) const;
	virtual int                          get_speed() const;
	virtual int                          get_spell_cost(t_spell spell) const;
	virtual int                          get_spell_points() const;
	virtual int        get_spell_power(t_spell spell, t_abstract_grail_data_source const& grail_data, int number) const;
	virtual bool       has_ability(t_creature_ability ability) const;
	virtual bool       knows_spell(t_spell spell) const;
	virtual t_artifact remove_backpack(int index);

	virtual bool                                get_controller() const; // true for the defender
	virtual t_abstract_grail_data_source const& get_grail_data() const = 0;
	virtual int                                 get_magic_resistance(t_spell spell) const; // k_spell_none for no certain spell
	virtual void set_spell(t_spell spell, t_combat_action_message const& message, int power, t_spell_source source) = 0;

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
	int               get_effect_power(t_spell spell) const
	{
		return m_spell_effects[spell].power;
	}
	int  get_leadership_luck_bonus() const;
	int  get_leadership_morale_bonus() const;
	int  get_original_number() const;
	int  get_permanent_deaths() const
	{
		return m_permanent_deaths;
	}
	int  get_salvageable_bodies() const // that can still be brought back to life
	{
		int bodies = get_original_number() - get_number() - m_permanent_deaths;

		if (bodies < 0)
			return 0;
		return bodies;
	}
	int  get_spell_power(t_spell spell, int number = k_whole_stack) const;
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
	int  modify_spell_damage(t_abstract_combat_creature const* caster, int damage, t_spell spell) const;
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
	void set_spell_points(int spell_points)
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
	int                             m_magic_resistance; // in percent
	int                             m_number;
	int                             m_original_place; // in the army, k_no_slot for summoned creatures
	int                             m_permanent_deaths;
	int                             m_shots;
	t_immunity_map                  m_spell_immunities; // of the artifacts of the creature itself
	int                             m_spell_points;
	t_spell_effect                  m_spell_effects[k_spell_count];
	t_immunity_map                  m_influence_immunities; // of the artifacts of others
};

#endif
