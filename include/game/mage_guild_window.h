// The window with the spells of a mage guild.
//
// Evidence: partial, only what the window of the spell book uses of this unit. The name of k_spell_frames is a guess.
#ifndef MAGE_GUILD_WINDOW_H
#define MAGE_GUILD_WINDOW_H

#include "bitmap_group_cache.h"
#include "button_cache.h"
#include "external_string.h"
#include "font.h"
#include "pointer_cache.h"

extern t_pointer_cache<t_font> k_script_font;
extern t_bitmap_group_cache    k_spell_frames;
extern t_button_cache          k_spellbook_index_button;
extern t_external_string       k_text_cost;

#endif
