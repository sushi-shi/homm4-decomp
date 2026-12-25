#include "precompiled.h"

#include "sound_configurations.h"

#include "configuration.h"
#include "va.h"

DATA(0x00ac7070)
int g_sound_volume = 0;
DATA(0x00ac7074)
int g_bink_volume = 0;

VA(0x0085e300, 0x6)
int get_sound_volume()
{
	return g_sound_volume;
}

VA(0x0085e310, 0x1a)
void set_sound_volume(int volume)
{
	g_sound_volume = volume;
	set_config_value("sound_volume", g_sound_volume, true);
}

// Dead in retail (never called):
int get_bink_volume()
{
	return g_bink_volume;
}

// Bink wants the volume in hundredths of a decibel: -10000 is silent, 0 is full.
VA(0x0085e330, 0x2a)
void set_bink_volume(int volume)
{
	g_bink_volume = volume;
	if (g_bink_volume < k_silent)
		g_bink_volume = k_silent;
	else if (g_bink_volume > 0)
		g_bink_volume = 0;
}
