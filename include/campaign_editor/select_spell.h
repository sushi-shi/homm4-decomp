#ifndef SELECT_SPELL_H
#define SELECT_SPELL_H

#include <bitset>

#include "spell.h"

class CWnd;

// Lets the user choose one of the allowed spells that a hero can learn. False if the dialog was
// canceled.
bool select_spell(CWnd* parent, t_spell& spell, std::bitset<k_spell_count> const& allowed_spells);

#endif
