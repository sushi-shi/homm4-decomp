// The game's films: Bink files inside its resource files. t_bink_wrapper opens one at the place where the open file
// stands and asks for one picture after another when its time has come. The original has the Bink library for this,
// the port FFmpeg. The film's sound plays through the mixer (sound.h) from the first picture on.
//
//     while the film plays:    movie_frame_is_early?  no -> decode_movie_frame, copy_movie_frame,
//                                                           next_movie_frame
#ifndef PLATFORM_MOVIE_H
#define PLATFORM_MOVIE_H

#include <stdint.h>
#include <stdio.h>

#include "fixed_ints.h"

namespace platform
{
	struct t_movie;

	struct t_movie_rect
	{
		i32 left;
		i32 top;
		i32 width;
		i32 height;
	};

	// Null if the file holds no film there. The file stays the caller's and must stay open as long as the film.
	// With selects_sound_track the film plays that track of its sound, otherwise the first.
	t_movie* open_movie(FILE* file, bool selects_sound_track, i32 sound_track);
	void     close_movie(t_movie* movie);

	i32 movie_width(t_movie* movie);
	i32 movie_height(t_movie* movie);
	i32 movie_frame_count(t_movie* movie);
	// The picture that decode_movie_frame decodes next, counted from 1 as Bink does.
	i32 movie_frame_number(t_movie* movie);
	// The first of the two numbers of the film's rate, which Bink's summary calls the frame rate: 15 of 15 / 1,
	// but 50000 of 50000 / 3333.
	i32 movie_frame_rate(t_movie* movie);

	// True while the time of the next picture has not come (BinkWait).
	bool movie_frame_is_early(t_movie* movie);
	void decode_movie_frame(t_movie* movie);
	// The decoded picture as pixels of screen.h. The rows are pitch bytes apart; height is that of the destination.
	void copy_movie_frame(t_movie* movie, uint16_t* pixels, i32 pitch, i32 height);
	// What the last decoded picture changed.
	i32          movie_changed_rect_count(t_movie* movie);
	t_movie_rect movie_changed_rect(t_movie* movie, i32 index);
	// Goes on to the next picture; after the last one to the first.
	void next_movie_frame(t_movie* movie);

	void pause_movie(t_movie* movie, bool paused);
	// 0 to 32768, the full volume.
	void set_movie_volume(t_movie* movie, i32 volume);
}

#endif
