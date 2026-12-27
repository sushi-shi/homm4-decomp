// The music: one piece plays at a time, and the others stay where they stopped.
#ifndef MUSIC_H
#define MUSIC_H

#include "fixed_ints.h"
#include "counted_ptr.h"
#include "sound_cache.h"

class t_playing_sound;

enum t_terrain_type : i32;

t_sound_cache                  get_music_playing();
t_counted_ptr<t_playing_sound> get_music_playing_pointer();
i32                            get_music_volume();
void                           set_music_volume(i32 volume);
void                           play_sound(t_sound& sound);
void                           clear_music_cache();
void                           play_music(t_sound_cache const& music);
void                           stop_music();

// Plays the music of a terrain.
void set_music(t_terrain_type terrain);

#endif
