// The sounds of the adventure map and of the dialogs.
#ifndef ADVENTURE_SOUNDS_H
#define ADVENTURE_SOUNDS_H

#include "cached_ptr.h"

class t_sound;

enum t_dialog_sound_type
{
	k_dialog_sound_military = 10, // dialogue.military
	k_dialog_sound_button = 31 // miscellaneous.button
};

t_cached_ptr<t_sound> get_dialog_sound(t_dialog_sound_type type);
void                  handle_adventure_sound_minimization(bool minimized);

#endif
