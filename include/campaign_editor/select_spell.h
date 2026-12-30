#ifndef SELECT_SPELL_H
#define SELECT_SPELL_H

#include <bitset>

#include "spell.h"

class CWnd;

// Lets the user choose one of the allowed spells that a hero can learn. False if the dialog was
// canceled.
//
// Evidence: the name of the file stands in the type information of its dialog's class. The
// function's name is ours: that of the file, as with the game's dialogs.
bool select_spell(CWnd* parent, t_spell& spell, std::bitset<k_spell_count> const& allowed_spells);

#endif
