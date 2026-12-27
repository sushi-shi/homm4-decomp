// What a spell or an attack in combat can be aimed at: a creature or an object that can be broken.
#ifndef ABSTRACT_TARGET_H
#define ABSTRACT_TARGET_H

#include "fixed_ints.h"
#include "spell.h"

class t_abstract_target
{
public:
	t_abstract_target()
	{
		m_wounds = 0;
	}

	virtual bool belongs_to(bool defender) const;
	virtual bool controlled_by(bool defender) const; // not the owner while hypnotized
	virtual bool is_active(t_spell spell) const;

	i32 get_wounds() const
	{
		return m_wounds;
	}

protected:
	i32 m_wounds;
};

#endif
