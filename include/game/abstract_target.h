// What a spell or an attack in combat can be aimed at: a creature or an object that can be broken.
//
// Evidence: the table 0x009707A0 has these three functions, and all three places hold the one that returns false. The base
// of t_combat_creature that holds it has one number behind the table: do_update_original_army (0x0040D210) gives it to the
// hero as its wounds.
#ifndef ABSTRACT_TARGET_H
#define ABSTRACT_TARGET_H

#include "spell.h"

class t_abstract_target
{
public:
	t_abstract_target()
		: m_wounds(0)
	{
	}

	virtual bool belongs_to(bool defender) const;
	virtual bool controlled_by(bool defender) const; // not the owner while hypnotized
	virtual bool is_active(t_spell spell) const;

	int get_wounds() const
	{
		return m_wounds;
	}

protected:
	int m_wounds;
};

#endif
