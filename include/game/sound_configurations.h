// How loud the sounds and the films are.
#ifndef SOUND_CONFIGURATIONS_H
#define SOUND_CONFIGURATIONS_H

#include "fixed_ints.h"

// The ends of a volume in hundredths of a decibel, the DSBVOLUME_MIN and
// DSBVOLUME_MAX of DirectSound.
i32 const k_silent = -10000;
i32 const k_loudest = 0;

i32  get_sound_volume();
void set_sound_volume(i32 volume);
i32  get_bink_volume();
void set_bink_volume(i32 volume);

extern i32 g_bink_volume; // in hundredths of a decibel

#endif
