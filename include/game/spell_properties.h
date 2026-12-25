// What the game knows about each spell: its texts, its cost, its power and what it does.
#ifndef SPELL_PROPERTIES_H
#define SPELL_PROPERTIES_H

#include <string>

#include "creature_type.h"
#include "spell.h"
#include "town_type.h"

// What is true for a spell, as bits. All but one are marks in the table of the spells.
//
// Evidence: the names are those of the functions below, which are known from the debug build of October 2002. The
// constants are ours.
int const k_spell_property_adventure = 0x1; // can be cast on the adventure map
int const k_spell_property_affects_elementals = 0x2;
int const k_spell_property_affects_enemies = 0x4;
int const k_spell_property_affects_friends = 0x8;
int const k_spell_property_affects_mechanical = 0x10;
int const k_spell_property_affects_undead = 0x20;
int const k_spell_property_affects_defense = 0x40;
int const k_spell_property_affects_magic = 0x80;
int const k_spell_property_affects_offense = 0x100;
int const k_spell_property_blessing = 0x200;
int const k_spell_property_cold = 0x400;
int const k_spell_property_combat = 0x800; // can be cast in a combat
int const k_spell_property_curse = 0x1000;
int const k_spell_property_damage = 0x2000;
int const k_spell_property_fear = 0x4000;
int const k_spell_property_fire = 0x8000;
int const k_spell_property_has_strength = 0x10000; // its base power is more than zero
int const k_spell_property_healing = 0x20000;
int const k_spell_property_high_priority = 0x40000; // a mage guild gets one of them for each level and alignment
int const k_spell_property_line_of_sight = 0x80000;
int const k_spell_property_mass_effect = 0x100000;
int const k_spell_property_mind = 0x200000;
int const k_spell_property_physical = 0x400000;
int const k_spell_property_resisted = 0x800000;
int const k_spell_property_resisted_if_enemy = 0x1000000;
int const k_spell_property_single_target = 0x2000000;
int const k_spell_property_summoning = 0x4000000;
int const k_spell_property_targets_bodies = 0x8000000;
int const k_spell_property_teachable = 0x10000000; // a hero can learn it

// The kinds of spells between which the computer chooses.
enum t_ai_spell_type
{
	k_ai_spell_none = -1,
	k_ai_spell_blessing,
	k_ai_spell_curse,
	k_ai_spell_damage,
	k_ai_spell_hand_of_death,
	k_ai_spell_healing,
	k_ai_spell_resurrection,
	k_ai_spell_sacrifice,
	k_ai_spell_summoning,
	k_ai_spell_type_count
};

t_ai_spell_type get_ai_spell_type(t_spell spell);
int             get_ai_spell_value(t_spell spell);
// The power for a hero of that level (0 for creatures), or how many creatures the spell summons.
int             get_basic_spell_power(t_spell spell, int level, int percentage);
// How many spells of a level a mage guild gets, from its own alignment or from a neighbouring one.
int             get_mage_guild_spell_count(int level, bool is_neighbour);
std::string     get_mage_guild_text(t_spell spell); // for a hero in a mage guild
std::string     get_short_spell_name(t_spell spell);
t_spell         get_spell(std::string keyword); // k_spell_none if there is no such keyword
t_town_type     get_spell_alignment(t_spell spell);
int             get_spell_cost(t_spell spell); // in spell points
std::string     get_spell_flavor_text(t_spell spell);
std::string     get_spell_help(t_spell spell);
std::string     get_spell_keyword(t_spell spell);
int             get_spell_level(t_spell spell);
std::string     get_spell_name(t_spell spell);
std::string     get_spellbook_text(t_spell spell);
t_creature_type get_summoned_creature(t_spell spell); // k_creature_none if it summons nothing
bool            spell_is(t_spell spell, int properties, bool all); // has all of them, or one of them
// The spell that has the same effect, for the few that only bring the effect of another one.
t_spell         translate_spell(t_spell spell);

inline bool affects_defense(t_spell spell)
{
	return spell_is(spell, k_spell_property_affects_defense, false);
}

inline bool affects_elementals(t_spell spell)
{
	return spell_is(spell, k_spell_property_affects_elementals, false);
}

inline bool affects_enemies(t_spell spell)
{
	return spell_is(spell, k_spell_property_affects_enemies, false);
}

inline bool affects_friends(t_spell spell)
{
	return spell_is(spell, k_spell_property_affects_friends, false);
}

inline bool affects_magic(t_spell spell)
{
	return spell_is(spell, k_spell_property_affects_magic, false);
}

inline bool affects_mechanical(t_spell spell)
{
	return spell_is(spell, k_spell_property_affects_mechanical, false);
}

inline bool affects_offense(t_spell spell)
{
	return spell_is(spell, k_spell_property_affects_offense, false);
}

inline bool affects_undead(t_spell spell)
{
	return spell_is(spell, k_spell_property_affects_undead, false);
}

inline bool can_resist(t_spell spell)
{
	return spell_is(spell, k_spell_property_resisted, false);
}

inline bool can_resist_if_enemy(t_spell spell)
{
	return spell_is(spell, k_spell_property_resisted_if_enemy, false);
}

inline bool has_strength(t_spell spell)
{
	return spell_is(spell, k_spell_property_has_strength, false);
}

inline bool is_adventure(t_spell spell)
{
	return spell_is(spell, k_spell_property_adventure, false);
}

inline bool is_blessing(t_spell spell)
{
	return spell_is(spell, k_spell_property_blessing, false);
}

inline bool is_cold(t_spell spell)
{
	return spell_is(spell, k_spell_property_cold, false);
}

inline bool is_combat(t_spell spell)
{
	return spell_is(spell, k_spell_property_combat, false);
}

inline bool is_curse(t_spell spell)
{
	return spell_is(spell, k_spell_property_curse, false);
}

inline bool is_damage(t_spell spell)
{
	return spell_is(spell, k_spell_property_damage, false);
}

inline bool is_fear(t_spell spell)
{
	return spell_is(spell, k_spell_property_fear, false);
}

inline bool is_fire(t_spell spell)
{
	return spell_is(spell, k_spell_property_fire, false);
}

inline bool is_healing(t_spell spell)
{
	return spell_is(spell, k_spell_property_healing, false);
}

inline bool is_high_priority(t_spell spell)
{
	return spell_is(spell, k_spell_property_high_priority, false);
}

inline bool is_line_of_sight(t_spell spell)
{
	return spell_is(spell, k_spell_property_line_of_sight, false);
}

inline bool is_mass_effect(t_spell spell)
{
	return spell_is(spell, k_spell_property_mass_effect, false);
}

inline bool is_mind(t_spell spell)
{
	return spell_is(spell, k_spell_property_mind, false);
}

inline bool is_physical(t_spell spell)
{
	return spell_is(spell, k_spell_property_physical, false);
}

inline bool is_single_target(t_spell spell)
{
	return spell_is(spell, k_spell_property_single_target, false);
}

inline bool is_summoning(t_spell spell)
{
	return spell_is(spell, k_spell_property_summoning, false);
}

inline bool is_teachable(t_spell spell)
{
	return spell_is(spell, k_spell_property_teachable, false);
}

inline bool targets_bodies(t_spell spell)
{
	return spell_is(spell, k_spell_property_targets_bodies, false);
}

#endif
