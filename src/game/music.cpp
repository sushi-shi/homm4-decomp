#include "precompiled.h"

#include "music.h"

#include <vector>

#include "configuration.h"
#include "sound.h"
#include "sound_configurations.h"
#include "terrain.h"

namespace
{
	struct t_sound_pair
	{
		t_sound_cache                  cache;
		t_counted_ptr<t_playing_sound> sound;
	};
}

// Everything that has played.
static std::vector<t_sound_pair> g_music_list;

namespace
{
	t_sound_pair g_playing_music;
}

static int g_music_volume = k_loudest;

t_sound_cache get_music_playing()
{
	return g_playing_music.cache;
}

// Never called.
t_counted_ptr<t_playing_sound> get_music_playing_pointer()
{
	return g_playing_music.sound;
}

int get_music_volume()
{
	return g_music_volume;
}

void set_music_volume(int volume)
{
	g_music_volume = volume;
	if (g_playing_music.sound != NULL)
	{
		if (g_playing_music.sound->is_playing())
		{
			g_playing_music.sound->set_volume(volume, false);
			if (volume <= k_silent)
				g_playing_music.sound->stop(true);
		}
		else
			g_playing_music.sound->play(g_music_volume, true, false);
	}
	set_config_value("music_volume", g_music_volume);
	set_bink_volume(g_music_volume);
}

// Never called.
void play_sound(t_sound& sound)
{
	if (g_music_volume > k_silent)
		sound.play(g_music_volume);
}

void clear_music_cache()
{
	t_sound_pair pair;

	for (int i = g_music_list.size() - 1; i >= 0; i--)
	{
		pair = g_music_list[i];
		pair.sound->stop(true);
	}
}

void play_music(t_sound_cache const& music)
{
	if (music == g_playing_music.cache)
	{
		if (g_playing_music.sound != NULL && (!g_playing_music.sound->is_playing() || g_playing_music.sound->is_fading_out()))
			g_playing_music.sound->play(g_music_volume, true, true);
		return;
	}

	if (g_playing_music.sound != NULL && g_playing_music.sound->is_playing())
		g_playing_music.sound->fade_out(true);
	if (!music.is_valid())
		return;

	int i;

	for (i = g_music_list.size() - 1; i >= 0; i--)
	{
		if (g_music_list[i].cache == music)
			break;
	}
	if (i >= 0)
	{
		g_playing_music = g_music_list[i];
		if (g_playing_music.sound != NULL)
			g_playing_music.sound->play(g_music_volume, true, true);
		return;
	}

	t_cached_ptr<t_sound> sound;

	g_playing_music.cache = music;
	sound = music.get();
	if (sound != NULL)
		g_playing_music.sound = sound->play(g_music_volume, true, true);
	else
		g_playing_music.sound = NULL;
	g_music_list.push_back(g_playing_music);
}

void stop_music()
{
	t_sound_cache no_music;

	play_music(no_music);
}

void set_music(t_terrain_type terrain)
{
	static t_sound_cache k_terrain_music[] = {
		t_sound_cache("terrain.water"),
		t_sound_cache("terrain.grass"),
		t_sound_cache("terrain.rough"),
		t_sound_cache("terrain.swamp"),
		t_sound_cache("terrain.volcanic"),
		t_sound_cache("terrain.snow"),
		t_sound_cache("terrain.sand"),
		t_sound_cache("terrain.dirt"),
		t_sound_cache("terrain.subterranean"),
	};

	play_music(k_terrain_music[get_basic_terrain(terrain)]);
}
