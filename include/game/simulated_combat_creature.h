// A stack in a combat that the computer only calculates.
#ifndef SIMULATED_COMBAT_CREATURE_H
#define SIMULATED_COMBAT_CREATURE_H

#include "fixed_ints.h"
#include "abstract_combat_creature.h"
#include "counted_object.h"
#include "spell.h"

class t_abstract_grail_data_source;
class t_combat_creature;
class t_creature_stack;

class t_simulated_combat_creature : public t_counted_object, public t_abstract_combat_creature
{
public:
	t_simulated_combat_creature(t_creature_stack* stack, i32 place, bool defender, double effectiveness,
                             t_abstract_grail_data_source const& grail_data, i32 magic_dampener);
	t_simulated_combat_creature(t_combat_creature const& creature);

	void   add_wounds(i32 damage, i32 time);
	bool   can_retaliate(t_simulated_combat_creature const& attacker) const;
	bool   can_shoot() const;
	void   cast_spell_on(t_spell spell, t_simulated_combat_creature& target);
	bool   casts_spells() const
	{
		return m_spell_points >= 10;
	}
	void   do_melee(t_simulated_combat_creature& target, i32 time);
	void   do_ranged_attack(t_simulated_combat_creature& target, i32 time);
	i32    get_damage(t_simulated_combat_creature const& target) const;
	double get_effectiveness() const
	{
		return m_effectiveness;
	}
	i32 get_first_casualty_time() const
	{
		return m_first_casualty_time;
	}
	virtual t_abstract_grail_data_source const& get_grail_data() const;
	i32                                         get_lifespan() const
	{
		return m_lifespan;
	}
	i32 get_position() const
	{
		return static_cast<i32>(m_position);
	}
	double get_spell_defense() const
	{
		return m_spell_defense;
	}
	double get_spell_offense() const
	{
		return m_spell_offense;
	}
	i32 get_total_hits() const
	{
		return m_number * get_hit_points() - m_wounds;
	}
	void   process_new_turn();
	void   resurrect(i32 hits);
	void   set_defense(double defense)
	{
		m_defense = defense;
	}
	void set_effectiveness(double effectiveness)
	{
		m_effectiveness = effectiveness;
	}
	void set_first_casualty_time(i32 time)
	{
		m_first_casualty_time = time;
	}
	void set_lifespan(i32 lifespan)
	{
		m_lifespan = lifespan;
	}
	void set_offense(double offense)
	{
		m_offense = offense;
	}
	void set_position(i32 position)
	{
		m_position = position;
	}
	void         set_spell(t_spell spell, i32 power, t_spell_source source);
	virtual void set_spell(t_spell spell, t_combat_action_message const& message, i32 power, t_spell_source source);

protected:
	void do_attack(t_simulated_combat_creature& target, bool first_strike, bool target_first_strike, i32 attacks, i32 time);
	void heal(i32 hits);
	void set_enchantment(t_spell spell, i32 multiplier, i32 divisor);

	double                              m_defense;
	double                              m_effectiveness;
	i32                                 m_first_casualty_time; // -1 as long as nobody died
	t_abstract_grail_data_source const& m_grail_data;
	i32                                 m_lifespan;
	double                              m_offense;
	double                              m_position;
	double                              m_spell_defense;
	double                              m_spell_offense;
};

#endif
