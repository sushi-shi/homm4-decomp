// The artifacts of the game as its tables describe them.
#ifndef DEFAULT_ARTIFACTS_H
#define DEFAULT_ARTIFACTS_H

#include <streambuf>

#include "artifact_type.h"
#include "hero_class.h"
#include "spell.h"

class t_artifact;
class t_artifact_effect_list;

t_artifact_effect_list const& get_class_effects(t_hero_class hero_class);
t_artifact_effect_list const& get_effects(t_artifact_type artifact);

t_artifact get_class_ability(t_hero_class hero_class);
t_artifact get_default_artifact(t_artifact_type type);
t_artifact get_parchment(t_spell spell);
t_artifact get_scroll_artifact(t_spell spell);

// The artifact of the file. False if it or its spell is unknown.
bool read_from_map(std::streambuf& stream, t_artifact& artifact);

#endif
