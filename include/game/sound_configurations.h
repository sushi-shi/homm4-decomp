// How loud the sounds and the films are.
#ifndef SOUND_CONFIGURATIONS_H
#define SOUND_CONFIGURATIONS_H

int const k_silent = -10000; // hundredths of a decibel, the DSBVOLUME_MIN of Direct Sound

int  get_sound_volume();
void set_sound_volume(int volume);
int  get_bink_volume();
void set_bink_volume(int volume);

extern int g_bink_volume; // in hundredths of a decibel

#endif
