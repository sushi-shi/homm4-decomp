// The game's sound. The game mixes nothing itself: t_sound_player gives each sound that plays a buffer, as
// DirectSound has them, fills it with samples and plays it, once or round and round. For a long sound it asks where
// the buffer is and writes the next samples into the half that was just played. The platform mixes all buffers
// that play and sends them to the system.
//
//     buffer   |#######################|.......................|      # being played, . refilled meanwhile
//              0                     half                    size
//
// Where a buffer is depends on the game's clock (clock.h), not on what the system has played: the game does the
// same whether or not anybody listens.
#ifndef PLATFORM_SOUND_H
#define PLATFORM_SOUND_H

#include "fixed_ints.h"

namespace platform
{
	struct t_sound_buffer;

	// False if the system cannot play sound. Then the game plays none.
	bool open_sound();
	void close_sound();

	// PCM samples of 8 bits (unsigned) or 16 bits (signed), one or two channels. size is in bytes.
	t_sound_buffer* create_sound_buffer(i32 channels, i32 samples_per_second, i32 bits_per_sample, i32 size);
	void            release_sound_buffer(t_sound_buffer* buffer);

	// The bytes from offset on, to write samples into; then unlock. A part of a buffer that plays is heard when the
	// buffer next comes to it, and a buffer is never heard further than it was written: one that is written whole
	// plays round and round, one that is written in parts is silent behind the last part until the next is there.
	void* lock_sound_buffer(t_sound_buffer* buffer, i32 offset, i32 size);
	void  unlock_sound_buffer(t_sound_buffer* buffer);

	// From where the buffer stands: at its start, or where it was stopped. Without loop it stops at the end and
	// stands at the start again.
	void play_sound_buffer(t_sound_buffer* buffer, bool loop);
	void stop_sound_buffer(t_sound_buffer* buffer);
	bool sound_buffer_is_playing(t_sound_buffer* buffer);
	// The byte that is played now.
	i32 sound_buffer_position(t_sound_buffer* buffer);

	// In hundredths of a decibel, as DirectSound: 0 is the full volume and -10000 silence; a balance below 0 makes
	// the right side quieter by that much, one above 0 the left side.
	void set_sound_buffer_volume(t_sound_buffer* buffer, i32 volume);
	void set_sound_buffer_balance(t_sound_buffer* buffer, i32 balance);
	i32  sound_buffer_balance(t_sound_buffer* buffer);

	// A decoder of MP3 data, where the original has the one of the Miles Sound System. It asks the reader for
	// the data as it needs them and gives samples of 16 bits, with the channels and the rate of the data.
	struct t_mp3_decoder;

	// Returns the number of bytes read, 0 at the end.
	typedef i32 (*t_mp3_reader)(void* user, void* data, i32 size);

	// Null if the system has no decoder.
	t_mp3_decoder* open_mp3_decoder(t_mp3_reader reader, void* user);
	// Fills data with samples and returns the number of bytes, less than size only at the end of the sound.
	i32  decode_mp3(t_mp3_decoder* decoder, void* data, i32 size);
	void close_mp3_decoder(t_mp3_decoder* decoder);
}

#endif
