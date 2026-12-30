#include "precompiled.h"

#include "sound_configurations.h"

#include "configuration.h"

int g_sound_volume = k_loudest;
int g_bink_volume = k_loudest;

int get_sound_volume()
{
	return g_sound_volume;
}

void set_sound_volume(int volume)
{
	g_sound_volume = volume;
	set_config_value("sound_volume", g_sound_volume);
}

// Never called.
int get_bink_volume()
{
	return g_bink_volume;
}

// Takes hundredths of a decibel, k_silent to k_loudest. t_bink_wrapper turns them into what
// Bink takes.
void set_bink_volume(int volume)
{
	g_bink_volume = volume;
	if (g_bink_volume < k_silent)
		g_bink_volume = k_silent;
	else if (g_bink_volume > k_loudest)
		g_bink_volume = k_loudest;
}
