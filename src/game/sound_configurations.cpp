#include "precompiled.h"

#include "sound_configurations.h"

#include "configuration.h"

i32 g_sound_volume = k_loudest;
i32 g_bink_volume = k_loudest;

i32 get_sound_volume()
{
	return g_sound_volume;
}

void set_sound_volume(i32 volume)
{
	g_sound_volume = volume;
	set_config_value("sound_volume", g_sound_volume);
}

// Never called.
i32 get_bink_volume()
{
	return g_bink_volume;
}

// Takes hundredths of a decibel, k_silent to k_loudest. t_bink_wrapper turns them into what
// Bink takes.
void set_bink_volume(i32 volume)
{
	g_bink_volume = volume;
	if (g_bink_volume < k_silent)
		g_bink_volume = k_silent;
	else if (g_bink_volume > k_loudest)
		g_bink_volume = k_loudest;
}
