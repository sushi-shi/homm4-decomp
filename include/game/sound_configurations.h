// How loud the sounds and the films are.
#ifndef SOUND_CONFIGURATIONS_H
#define SOUND_CONFIGURATIONS_H

// The ends of a volume in hundredths of a decibel, the DSBVOLUME_MIN and DSBVOLUME_MAX of
// DirectSound. The names are ours.
int const k_silent = -10000;
int const k_loudest = 0;

int  get_sound_volume();
void set_sound_volume(int volume);
int  get_bink_volume();
void set_bink_volume(int volume);

extern int g_bink_volume; // in hundredths of a decibel

#endif
