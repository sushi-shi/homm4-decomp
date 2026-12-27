// The picture of the spell that an artifact teaches or casts.
#ifndef ARTIFACT_SPELL_ICON_H
#define ARTIFACT_SPELL_ICON_H

#include "fixed_ints.h"
#include "cached_ptr.h"

class t_artifact;
class t_bitmap_layer;

t_cached_ptr<t_bitmap_layer> get_artifact_spell_icon(t_artifact const& artifact, i32 size);

#endif
