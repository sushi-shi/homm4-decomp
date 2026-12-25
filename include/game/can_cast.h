// Whether a creature may cast a spell on another one, and why not. The reason goes into the string
// `help`, unless that is 0.
#ifndef CAN_CAST_H
#define CAN_CAST_H

#include <string>

#include "spell.h"

class t_abstract_combat_creature;
class t_combat_creature;
class t_combat_creature_list;
class t_external_string;

struct t_map_point_2d;

extern t_external_string const k_text_cannot_see_cell;
extern t_external_string const k_text_cast_spell;
extern t_external_string const k_text_no_enemies;

bool        can_affect(t_spell spell, t_combat_creature const& target);
bool        can_affect(t_combat_creature const& caster, t_spell spell, t_combat_creature const& target);
bool        can_affect_target(t_abstract_combat_creature const& caster, t_spell spell, t_abstract_combat_creature const& target);
bool        can_cast(t_combat_creature const& caster, t_spell spell, t_combat_creature const& target, std::string* help);
bool        check_illusion(t_abstract_combat_creature const& caster, t_spell spell, t_abstract_combat_creature const& target,
                           std::string* help);
bool        check_line_of_sight(t_combat_creature const& caster, t_spell spell, t_combat_creature const& target,
                                std::string* help);
bool        check_line_of_sight(t_combat_creature const& caster, t_spell spell, t_map_point_2d const& target, std::string* help);
bool        check_song_of_peace(t_combat_creature const& caster, t_spell spell, std::string* help);
bool        check_steal_enchantment(t_combat_creature const& caster, t_spell spell); // whether there is somebody to steal it for
bool        contains_enemies(t_combat_creature const& caster, t_spell spell, t_combat_creature_list const& creatures,
                             std::string* help);
std::string replace_spell_keywords(std::string const& text, t_combat_creature const& caster, t_spell spell,
                                   t_combat_creature const* target);

#endif
