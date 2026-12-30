// What the game knows about each artifact: its texts, its picture, its price and
// where a hero wears it.
#ifndef ARTIFACT_PROPERTIES_H
#define ARTIFACT_PROPERTIES_H

#include <string>

#include "fixed_ints.h"
#include "artifact_type.h"
#include "cached_ptr.h"
#include "spell.h"

class t_bitmap_layer;

bool                         allowed_by_default(t_artifact_type artifact); // may a random map have it
std::string                  get_artifact_type_name(t_artifact_type artifact);
i32                          get_cost(t_artifact_type artifact);
i32                          get_expansion_version(t_artifact_type artifact); // the t_expansion_version that brought it
std::string                  get_help_text(t_artifact_type artifact);
t_cached_ptr<t_bitmap_layer> get_icon(t_artifact_type artifact);
t_artifact_level             get_level(t_artifact_type artifact);
std::string                  get_name(t_artifact_type artifact, bool with_article);
std::string                  get_pickup_text(t_artifact_type artifact);
std::string                  get_history_text(t_artifact_type artifact);
t_spell                      get_potion_effect(t_artifact_type artifact); // whose animation and sound its use has in combat
t_artifact_slot              get_slot(t_artifact_type artifact);
bool                         is_cut(t_artifact_type artifact); // no part of the finished game

#endif
