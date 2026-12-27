#ifndef SELECT_SKILL_H
#define SELECT_SKILL_H

#include <bitset>

#include "skill.h"

class CWnd;

// Lets the user choose one of the allowed skills and its mastery. False if the dialog was canceled.
//
// Evidence: the name of the file stands in the type information of its dialog's class. The
// function's name is ours: that of the file, as with the game's dialogs.
bool select_skill(CWnd* parent, t_skill& skill, std::bitset<k_skill_type_count> const& allowed_skills);

#endif
