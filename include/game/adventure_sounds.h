// The sounds of the adventure map and of the dialogs.
#ifndef ADVENTURE_SOUNDS_H
#define ADVENTURE_SOUNDS_H

#include "cached_ptr.h"

class t_sound;

enum t_dialog_sound_type
{
	k_dialog_sound_experience = 3, // the number of "dialogue.experience" in the list of the keywords
	k_dialog_sound_luck = 6,
	k_dialog_sound_mana = 8,
	k_dialog_sound_military = 10,
	k_dialog_sound_morale = 11,
	k_dialog_sound_stables = 23,
	k_dialog_sound_thieves_guild = 25,
	k_dialog_sound_button = 31 // miscellaneous.button
};

t_cached_ptr<t_sound> get_dialog_sound(t_dialog_sound_type type);
void                  handle_adventure_sound_minimization(bool minimized);

#endif
