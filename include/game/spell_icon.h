// The pictures of the spells.
#ifndef SPELL_ICON_H
#define SPELL_ICON_H

#include "bitmap_layer.h"
#include "cached_ptr.h"
#include "spell.h"

t_cached_ptr<t_bitmap_layer> get_spell_icon(t_spell spell, int size);

#endif
