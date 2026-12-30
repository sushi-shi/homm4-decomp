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
	}; // SIZE(t_sound_pair, 0xc)
}

// Everything that has played.
DATA_AT(0x00ac00c8)
static std::vector<t_sound_pair> g_music_list;

namespace
{
	DATA_AT(0x00ac00b8)
	t_sound_pair g_playing_music;
}

DATA_AT(0x00ac00d8)
static int g_music_volume = k_loudest;

VA(0x007a41b0, 0x25)
t_sound_cache get_music_playing()
{
	return g_playing_music.cache;
}

// Dead in retail (never called).
t_counted_ptr<t_playing_sound> get_music_playing_pointer()
{
	return g_playing_music.sound;
}

VA(0x007a41e0, 0x6)
int get_music_volume()
{
	return g_music_volume;
}

VA(0x007a41f0, 0x65)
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

// Dead in retail (never called).
//
// Evidence: the size and the calls of the debug build. What it compares with takes four bytes, as
// k_silent does.
void play_sound(t_sound& sound)
{
	if (g_music_volume > k_silent)
		sound.play(g_music_volume);
}

VA(0x007a4260, 0x12e)
void clear_music_cache()
{
	t_sound_pair pair;

	for (int i = g_music_list.size() - 1; i >= 0; i--)
	{
		pair = g_music_list[i];
		pair.sound->stop(true);
	}
}

VA(0x007a4390, 0x284)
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

VA(0x007a4620, 0x73)
void stop_music()
{
	t_sound_cache no_music;

	play_music(no_music);
}

VA(0x007a46a0, 0x432)
void set_music(t_terrain_type terrain)
{
	DATA_AT(0x00ac0068)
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
