// A stack in a combat that the computer only calculates.
//
// Evidence: the debug build has the members of the list of these before the maps and sets of
// abstract_combat_creature.h, so t_simulated_combat was complete before this class. That it has a
// header of its own is the simplest form of this; the name of the header is ours.
#ifndef SIMULATED_COMBAT_CREATURE_H
#define SIMULATED_COMBAT_CREATURE_H

#include "abstract_combat_creature.h"
#include "counted_object.h"
#include "spell.h"

class t_abstract_grail_data_source;
class t_combat_creature;
class t_creature_stack;

class t_simulated_combat_creature : public t_counted_object, public t_abstract_combat_creature
{
public:
	t_simulated_combat_creature(t_creature_stack* stack, int place, bool defender, double effectiveness,
	                            t_abstract_grail_data_source const& grail_data, int magic_dampener);
	t_simulated_combat_creature(t_combat_creature const& creature);

	void   add_wounds(int damage, int time);
	bool   can_retaliate(t_simulated_combat_creature const& attacker) const;
	bool   can_shoot() const;
	void   cast_spell_on(t_spell spell, t_simulated_combat_creature& target);
	bool   casts_spells() const
	{
		return m_spell_points >= 10;
	}
	void   do_melee(t_simulated_combat_creature& target, int time);
	void   do_ranged_attack(t_simulated_combat_creature& target, int time);
	int    get_damage(t_simulated_combat_creature const& target) const;
	double get_effectiveness() const
	{
		return m_effectiveness;
	}
	int get_first_casualty_time() const
	{
		return m_first_casualty_time;
	}
	virtual t_abstract_grail_data_source const& get_grail_data() const;
	int                                         get_lifespan() const
	{
		return m_lifespan;
	}
	int get_position() const
	{
		return static_cast<int>(m_position);
	}
	double get_spell_defense() const
	{
		return m_spell_defense;
	}
	double get_spell_offense() const
	{
		return m_spell_offense;
	}
	int get_total_hits() const
	{
		return m_number * get_hit_points() - m_wounds;
	}
	void   process_new_turn();
	void   resurrect(int hits);
	void   set_defense(double defense)
	{
		m_defense = defense;
	}
	void set_effectiveness(double effectiveness)
	{
		m_effectiveness = effectiveness;
	}
	void set_first_casualty_time(int time)
	{
		m_first_casualty_time = time;
	}
	void set_lifespan(int lifespan)
	{
		m_lifespan = lifespan;
	}
	void set_offense(double offense)
	{
		m_offense = offense;
	}
	void set_position(int position)
	{
		m_position = position;
	}
	void         set_spell(t_spell spell, int power, t_spell_source source);
	virtual void set_spell(t_spell spell, t_combat_action_message const& message, int power, t_spell_source source);

protected:
	void do_attack(t_simulated_combat_creature& target, bool first_strike, bool target_first_strike, int attacks, int time);
	void heal(int hits);
	void set_enchantment(t_spell spell, int multiplier, int divisor);

	double                              m_defense;
	double                              m_effectiveness;
	int                                 m_first_casualty_time; // -1 as long as nobody died
	t_abstract_grail_data_source const& m_grail_data;
	int                                 m_lifespan;
	double                              m_offense;
	double                              m_position;
	double                              m_spell_defense;
	double                              m_spell_offense;
}; // SIZE(t_simulated_combat_creature, 0x97c)

#endif
