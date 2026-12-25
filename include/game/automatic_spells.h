// The spells that a hero gets with a skill.
#ifndef AUTOMATIC_SPELLS_H
#define AUTOMATIC_SPELLS_H

#include <vector>

#include "skill.h"
#include "spell.h"

struct t_automatic_spell_set
{
	std::vector<t_skill> skills; // that the hero needs
	std::vector<t_spell> spells; // it gets one of them, unless it knows one already
}; // SIZE(t_automatic_spell_set, 0x20)

std::vector<t_automatic_spell_set> const& get_automatic_spells();

#endif
