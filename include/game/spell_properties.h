// The properties of the spells. This header has only what the scripts and the artifacts use.
#ifndef SPELL_PROPERTIES_H
#define SPELL_PROPERTIES_H

#include <string>

#include "spell.h"

// The property of the spells that a hero can learn from a script; the name is ours.
int const k_spell_property_learnable = 0x10000000;
int const k_spell_property_2000000 = 0x2000000; // a creature that casts spells takes such a spell first

std::string get_spell_keyword(t_spell spell);
int  get_spell_cost(t_spell spell); // in spell points
int  get_spell_level(t_spell spell);
bool spell_is(t_spell spell, int properties, bool all);

#endif
