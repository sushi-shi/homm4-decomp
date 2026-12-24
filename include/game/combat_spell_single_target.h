// A spell that is cast on one creature.
#ifndef COMBAT_SPELL_SINGLE_TARGET_H
#define COMBAT_SPELL_SINGLE_TARGET_H

#include "combat_spell.h"
#include "counted_ptr.h"
#include "external_string.h"
#include "town_type.h"

// Why the town gate does not work, on the adventure map and in combat.
extern t_external_string const k_text_spells_no_town;
extern t_external_string const k_text_spells_town_blocked;

class t_combat_spell_single_target : public t_combat_spell
{
public:
	t_combat_spell_single_target(t_battlefield& battlefield, t_spell spell) : t_combat_spell(battlefield, spell)
	{
	}

	virtual bool            begin_casting();
	virtual void            begin_remote_casting(std::list<t_combat_target> const& targets);
	virtual bool            can_cast(t_screen_point const& point) const;
	virtual bool            cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power, bool mirrored);
	virtual void            cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power);
	virtual void            execute(t_combat_creature& target);
	virtual void            execute_mirror_spell(t_counted_ptr<t_combat_creature> target, int power);
	virtual t_action_list   generate_combat_ai_action_list(t_combat_ai& ai);
	virtual void            initiate_remote_casting();
	virtual t_mouse_window* mouse_move(t_screen_point const& point, std::string& help_text);
	virtual bool            left_click(t_screen_point const& point);

	void set_target(t_counted_ptr<t_combat_creature> target)
	{
		m_target = target;
	}

protected:
	virtual t_mouse_window* get_spell_cursor() const;

	t_counted_ptr<t_combat_creature> m_target;
};

// How much of the enemy army belongs to the town, from 0 to 1.
double get_enemy_alignment_ratio(t_battlefield& battlefield, bool defender, t_town_type alignment);
double get_poison_value(t_combat_creature const& target, int poison);
// The spell points for the dearest spell that the creature can cast, at least 1.
int    get_spell_cost_per_turn(t_combat_creature const& creature);

#endif
