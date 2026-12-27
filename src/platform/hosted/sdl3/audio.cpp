// The sound device of audio.h: SDL3's default one. It asks for the mix block by block, so a sound is heard from
// the next block on, however busy the game is, and nothing is queued ahead.
#include "../audio.h"

#include "../host.h"

#include "platform/notice.h"

#include <SDL3/SDL.h>

#include <vector>

namespace platform::audio
{
namespace
{
	SDL_AudioStream* g_stream = nullptr;

	void SDLCALL give_block(void*, SDL_AudioStream* stream, i32 wanted_bytes, i32)
	{
		// Never given back: the device asks for blocks until the game closes the sound, among the last things of the
		// program, when a local object of this kind would be gone already.
		static std::vector<std::int16_t>& block = *new std::vector<std::int16_t>;
		i32                              frames = wanted_bytes / (k_channels * static_cast<i32>(sizeof(std::int16_t)));

		block.resize(frames * k_channels);
		mix(block.data(), frames);
		if (!SDL_PutAudioStreamData(stream, block.data(), frames * k_channels * sizeof(std::int16_t)))
			report("sound device", "it took no samples: %s", SDL_GetError());
	}
}

bool open_device()
{
	SDL_AudioSpec format = { SDL_AUDIO_S16, k_channels, k_frames_per_second };

	if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
	{
		host::log("no sound: %s", SDL_GetError());
		return false;
	}
	g_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &format, give_block, nullptr);
	if (g_stream == nullptr)
	{
		host::log("no sound: %s", SDL_GetError());
		SDL_QuitSubSystem(SDL_INIT_AUDIO);
		return false;
	}
	SDL_ResumeAudioStreamDevice(g_stream);
	return true;
}

void close_device()
{
	SDL_DestroyAudioStream(g_stream);
	g_stream = nullptr;
	SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

void lock_device()
{
	SDL_LockAudioStream(g_stream);
}

void unlock_device()
{
	SDL_UnlockAudioStream(g_stream);
}
}
