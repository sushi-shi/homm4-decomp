// The mix of everything that sounds, and the output that asks for it. sound.cpp mixes the game's buffers;
// sdl3/audio.cpp gives the mix to the system's device. Only the platform library includes this.
//
//     the game's buffers --mix()--> output: the system's device, which asks for a block when it needs one
//                                           the file of HOMM4_AUDIO_RENDER, written up to the game's clock
#ifndef PLATFORM_HOSTED_AUDIO_H
#define PLATFORM_HOSTED_AUDIO_H

#include <cstdint>

#include "fixed_ints.h"

namespace platform::audio
{
	// A frame is one sample for each channel. The mix has 44100 frames a second of two samples of 16 bits, left
	// and right.
	i32 const k_frames_per_second = 44100;
	i32 const k_channels = 2;

	// The next frames of the mix. The device calls it when it wants them: on Linux from a thread of the system,
	// in a browser between two turns of the game.
	void mix(std::int16_t* samples, i32 frames);

	// The system's device. False, with a line in the log, if there is none.
	bool open_device();
	void close_device();
	// While the game changes what mix() reads, the device does not call it.
	void lock_device();
	void unlock_device();

	// Writes the file of HOMM4_AUDIO_RENDER up to the game's clock. The game's own calls do that; the host calls
	// it at the end, for what sounded after the last of them.
	void render();
}

#endif
