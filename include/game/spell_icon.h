// The pictures of the spells.
#ifndef SPELL_ICON_H
#define SPELL_ICON_H

#include "fixed_ints.h"
#include "cached_ptr.h"
#include "spell.h"

class t_bitmap_layer;

t_cached_ptr<t_bitmap_layer> get_spell_icon(t_spell spell, i32 size);

#endif
