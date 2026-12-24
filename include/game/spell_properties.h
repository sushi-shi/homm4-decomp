// The properties of the spells. This header has only the functions that the units matched so far use.
#ifndef SPELL_PROPERTIES_H
#define SPELL_PROPERTIES_H

#include <string>

#include "spell.h"
#include "town_type.h"

// The property of the spells that a hero can learn from a script; the name is ours.
int const k_spell_property_learnable = 0x10000000;
int const k_spell_property_2000000 = 0x2000000; // a creature that casts spells takes such a spell first

t_town_type get_spell_alignment(t_spell spell);
std::string get_spell_keyword(t_spell spell);
int         get_spell_cost(t_spell spell); // in spell points
int         get_spell_level(t_spell spell);
std::string get_spell_help(t_spell spell);
std::string get_spell_name(t_spell spell);
int         get_basic_spell_power(t_spell spell, int skill_power, int percentage);
bool        spell_is(t_spell spell, int properties, bool all);

#endif
