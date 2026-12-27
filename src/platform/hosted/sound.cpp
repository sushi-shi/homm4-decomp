// The sound buffers of platform/sound.h and their mix (audio.h).
//
// A buffer that plays is in two places at once. The game is told where it is by the game's clock: so much time since
// it started, so many frames, whether or not anybody listens, and the same in every replay. The device hears it
// from the block on that it asks for next, at its own pace, which is a few milliseconds later and never quite the
// clock's. The game refills a long sound behind its own place:
//
//                     the game's place
//                           v
//     buffer   |=====old====|+++++++++++|-----------|      = played by the game's clock: written anew now
//                        ^                                  + written, still to play
//                 the device's place                        - not written again yet
//
// What the game writes over before the device has played it is kept for the device (`kept`), and the device never
// plays on into what was not written again (`written_end`): there it is silent until the game has written. A
// buffer that was written whole is played round and round.
#include "platform/sound.h"

#include "audio.h"
#include "host.h"

#include "platform/notice.h"

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <memory>
#include <vector>

struct platform::t_sound_buffer
{
	i32                       channels;
	i32                       frames_per_second;
	i32                       bytes_per_sample;
	std::vector<std::uint8_t> bytes;

	// --- On the game's clock ---

	bool is_playing = false;
	bool loops = false;
	// The clock when it began to play at the frame `origin`. While it does not play it stands at `origin`.
	std::uint32_t started = 0;
	std::int64_t  origin = 0;
	i32           volume = 0;
	i32           balance = 0;
	// The frame behind the part that the game writes between lock and unlock, counted on through the laps of the
	// buffer.
	std::int64_t locked_end = 0;

	// --- What the device hears. The game changes these under the device's lock. ---

	bool is_heard = false;
	// The game released it while its end was still to be heard. It goes when the device has played it.
	bool is_given_up = false;
	// The frame behind the last written part, counted on through the laps.
	std::int64_t written_end = 0;
	// The device came to written_end. It goes on where the game is when the game writes again.
	bool has_run_dry = false;
	// The next frame for the device, counted on through the laps, and how far it is into it in 65536ths. Each
	// frame of the mix moves it on by `step`.
	std::int64_t  heard_frame = 0;
	std::uint32_t heard_fraction = 0;
	std::uint32_t step = 0;
	// The frames from kept_first on as they were before the game wrote over them.
	std::vector<std::uint8_t> kept;
	std::int64_t              kept_first = 0;
	// 65536 is the full volume.
	i32 left_gain = 0;
	i32 right_gain = 0;

	i32 frame_size() const
	{
		return channels * bytes_per_sample;
	}
	std::int64_t frame_count() const
	{
		return bytes.size() / frame_size();
	}
	std::int64_t kept_end() const
	{
		return kept_first + kept.size() / frame_size();
	}
};

namespace platform
{
namespace
{
	enum t_output
	{
		k_output_none,   // the game has no sound, has not opened it, or plays a replay to nobody
		k_output_device, // the system's device asks for the mix
		k_output_file    // HOMM4_AUDIO_RENDER: the mix goes to a WAV file, up to the game's clock
	};

	struct t_close_file
	{
		void operator()(FILE* file) const
		{
			fclose(file);
		}
	};

	std::int64_t const k_whole_buffer = std::numeric_limits<std::int64_t>::max();
	i32 const          k_full_gain = 65536;
	i32 const          k_silence = -10000; // DirectSound's DSBVOLUME_MIN
	i32 const          k_wave_header_size = 44;

	t_output                             g_output = k_output_none;
	std::unique_ptr<FILE, t_close_file>  g_file;
	std::uint32_t                        g_file_started = 0;
	std::int64_t                         g_file_frames = 0;
	// The buffers that the device hears, in the order they began. Under the device's lock.
	std::vector<t_sound_buffer*> g_heard;

	// The device mixes in a thread of its own; a file is written by the game's thread itself.
	class t_device_lock
	{
	public:
		t_device_lock()
		{
			if (g_output == k_output_device)
				audio::lock_device();
		}
		~t_device_lock()
		{
			if (g_output == k_output_device)
				audio::unlock_device();
		}
		t_device_lock(t_device_lock const&) = delete;
		t_device_lock& operator=(t_device_lock const&) = delete;
	};

	// Where the buffer is on the game's clock, in frames from its start, the laps counted on.
	std::int64_t frame_now(t_sound_buffer const& buffer)
	{
		if (!buffer.is_playing)
			return buffer.origin;
		return buffer.origin
		     + static_cast<std::int64_t>(host::clock_unread() - buffer.started) * buffer.frames_per_second / 1000;
	}

	// A buffer that does not loop stops at its end and stands at its start again.
	void settle(t_sound_buffer& buffer)
	{
		if (buffer.is_playing && !buffer.loops && frame_now(buffer) >= buffer.frame_count())
		{
			buffer.is_playing = false;
			buffer.origin = 0;
		}
	}

	// Hundredths of a decibel below the full volume, as a factor.
	i32 gain(i32 millibels)
	{
		if (millibels <= k_silence)
			return 0;
		if (millibels >= 0)
			return k_full_gain;
		return std::lround(k_full_gain * std::pow(10.0, millibels / 2000.0));
	}

	// A balance to the left makes the right side quieter, and the other way round.
	void set_gains(t_sound_buffer& buffer)
	{
		buffer.left_gain = gain(buffer.volume - std::max(buffer.balance, 0));
		buffer.right_gain = gain(buffer.volume + std::min(buffer.balance, 0));
	}

	void forget(t_sound_buffer& buffer)
	{
		buffer.is_heard = false;
		g_heard.erase(std::find(g_heard.begin(), g_heard.end(), &buffer));
	}

	// The device goes on at this frame, with nothing kept from before.
	void hear_from(t_sound_buffer& buffer, std::int64_t frame)
	{
		buffer.heard_frame = frame;
		buffer.heard_fraction = 0;
		buffer.has_run_dry = false;
		buffer.kept.clear();
		buffer.kept_first = frame;
	}

	// One sample of a frame as 16 bits: from what was kept of it, or from the buffer.
	i32 sample(t_sound_buffer const& buffer, std::int64_t frame, i32 channel)
	{
		std::uint8_t const* bytes = frame < buffer.kept_end()
		                              ? &buffer.kept[(frame - buffer.kept_first) * buffer.frame_size()]
		                              : &buffer.bytes[frame % buffer.frame_count() * buffer.frame_size()];

		bytes += channel * buffer.bytes_per_sample;
		// Samples of 8 bits are unsigned, with 128 for silence.
		if (buffer.bytes_per_sample == 1)
			return (*bytes - 128) * 256;

		std::int16_t value;

		memcpy(&value, bytes, sizeof(value));
		return value;
	}

	// Adds the next frames of a buffer to the mix. False when the device has played it to its end.
	bool add(t_sound_buffer& buffer, std::int32_t* sum, i32 frames)
	{
		std::int64_t end = buffer.loops ? buffer.written_end : std::min(buffer.written_end, buffer.frame_count());

		for (i32 i = 0; i < frames; i++)
		{
			if (!buffer.loops && buffer.heard_frame >= buffer.frame_count())
				return false;
			if (buffer.heard_frame >= buffer.written_end)
			{
				buffer.has_run_dry = true;
				return true;
			}

			// Between two frames the sample lies on the line from one to the other.
			std::int64_t next = buffer.heard_frame + 1 < end ? buffer.heard_frame + 1 : buffer.heard_frame;
			i32          values[audio::k_channels];

			for (i32 channel = 0; channel < buffer.channels; channel++)
			{
				i32 here = sample(buffer, buffer.heard_frame, channel);
				i32 there = sample(buffer, next, channel);

				values[channel] = here + (there - here) * static_cast<i32>(buffer.heard_fraction >> 1) / 32768;
			}
			if (buffer.channels == 1)
				values[1] = values[0];
			sum[2 * i] += static_cast<std::int64_t>(values[0]) * buffer.left_gain / k_full_gain;
			sum[2 * i + 1] += static_cast<std::int64_t>(values[1]) * buffer.right_gain / k_full_gain;
			buffer.heard_fraction += buffer.step;
			buffer.heard_frame += buffer.heard_fraction >> 16;
			buffer.heard_fraction &= 0xffff;
		}
		return true;
	}

	void put_32(std::uint8_t* bytes, std::uint32_t value)
	{
		for (i32 i = 0; i < 4; i++)
			bytes[i] = value >> 8 * i;
	}

	// The header of a WAV file with so many bytes of samples.
	void write_wave_header(std::uint32_t size)
	{
		i32 const    frame_size = audio::k_channels * sizeof(std::int16_t);
		std::uint8_t header[k_wave_header_size] = { 'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ',
			                                        16, 0, 0, 0, 1, 0, audio::k_channels, 0 };

		put_32(header + 4, k_wave_header_size - 8 + size);
		put_32(header + 24, audio::k_frames_per_second);
		put_32(header + 28, audio::k_frames_per_second * frame_size);
		header[32] = frame_size;
		header[34] = 8 * sizeof(std::int16_t);
		memcpy(header + 36, "data", 4);
		put_32(header + 40, size);
		fseek(g_file.get(), 0, SEEK_SET);
		fwrite(header, 1, sizeof(header), g_file.get());
		fseek(g_file.get(), 0, SEEK_END);
	}
}

void audio::mix(std::int16_t* samples, i32 frames)
{
	// Never given back, as the block of the device that asks for the mix (sdl3/audio.cpp).
	static std::vector<std::int32_t>& sum = *new std::vector<std::int32_t>;

	sum.assign(frames * k_channels, 0);
	for (std::size_t i = 0; i < g_heard.size();)
	{
		t_sound_buffer* buffer = g_heard[i];

		if (add(*buffer, sum.data(), frames))
		{
			i++;
			continue;
		}
		forget(*buffer);
		if (buffer->is_given_up)
			delete buffer;
	}
	// What is louder than 16 bits hold is held there, as a sound card does.
	for (i32 i = 0; i < frames * k_channels; i++)
		samples[i] = std::clamp(sum[i], -32768, 32767);
}

void audio::render()
{
	if (g_output != k_output_file)
		return;

	std::int64_t frames = static_cast<std::int64_t>(host::clock_unread() - g_file_started) * k_frames_per_second / 1000
	                    - g_file_frames;

	if (frames <= 0)
		return;

	std::vector<std::int16_t> samples(frames * k_channels);

	mix(samples.data(), frames);
	g_file_frames += frames;
	if (fwrite(samples.data(), sizeof(std::int16_t), samples.size(), g_file.get()) != samples.size())
		report("sound output", "HOMM4_AUDIO_RENDER: %s", strerror(errno));
	write_wave_header(g_file_frames * k_channels * sizeof(std::int16_t));
}

bool open_sound()
{
	std::string render = host::environment("HOMM4_AUDIO_RENDER");

	if (render.empty())
	{
		// A replay plays to nobody: the sounds run on the game's clock and are mixed nowhere. The device would ask
		// for its blocks in the host's time, from a thread of its own, and a run would no longer repeat.
		if (host::unattended())
			return true;
		if (!audio::open_device())
			return false;
		g_output = k_output_device;
		return true;
	}
	g_file.reset(fopen(render.c_str(), "wb"));
	if (g_file == nullptr)
	{
		report("sound output", "HOMM4_AUDIO_RENDER: cannot write %s: %s", render.c_str(), strerror(errno));
		return false;
	}
	g_file_started = host::clock_unread();
	g_file_frames = 0;
	write_wave_header(0);
	g_output = k_output_file;
	return true;
}

void close_sound()
{
	audio::render();
	if (g_output == k_output_device)
		audio::close_device();
	g_output = k_output_none;
	g_file.reset();
	for (t_sound_buffer* buffer : g_heard)
	{
		buffer->is_heard = false;
		if (buffer->is_given_up)
			delete buffer;
	}
	g_heard.clear();
}

t_sound_buffer* create_sound_buffer(i32 channels, i32 samples_per_second, i32 bits_per_sample, i32 size)
{
	t_sound_buffer* buffer = new t_sound_buffer;

	buffer->channels = channels;
	buffer->frames_per_second = samples_per_second;
	buffer->bytes_per_sample = bits_per_sample / 8;
	buffer->bytes.resize(size);
	buffer->step = (static_cast<std::uint64_t>(samples_per_second) << 16) / audio::k_frames_per_second;
	set_gains(*buffer);
	return buffer;
}

void release_sound_buffer(t_sound_buffer* buffer)
{
	stop_sound_buffer(buffer);

	t_device_lock lock;

	if (buffer->is_heard)
		buffer->is_given_up = true;
	else
		delete buffer;
}

void* lock_sound_buffer(t_sound_buffer* buffer, i32 offset, i32 size)
{
	audio::render();
	settle(*buffer);

	t_device_lock lock;
	std::int64_t  count = buffer->frame_count();
	std::int64_t  now = frame_now(*buffer);
	std::int64_t  first = offset / buffer->frame_size();

	if (buffer->is_heard)
	{
		// A device that ran dry, or fell half a buffer behind a clock that runs faster than it plays, goes on where
		// the game is.
		if (buffer->has_run_dry || now - buffer->heard_frame > count / 2)
			hear_from(*buffer, now);
		if (buffer->heard_frame >= buffer->kept_end())
		{
			buffer->kept.clear();
			buffer->kept_first = buffer->heard_frame;
		}
		// What the device has not played of the frames before the game's place.
		for (std::int64_t frame = buffer->kept_end(); frame < now; frame++)
		{
			std::uint8_t const* bytes = &buffer->bytes[frame % count * buffer->frame_size()];

			buffer->kept.insert(buffer->kept.end(), bytes, bytes + buffer->frame_size());
		}
	}
	// The part is played when the buffer comes to it: of the laps, that one in which the part starts nearest to
	// the game's place. A writer keeps less than half the buffer ahead, and may be a little late.
	std::int64_t ahead = (first - now % count + count) % count;

	if (ahead > count / 2)
		ahead -= count;
	buffer->locked_end = size == static_cast<i32>(buffer->bytes.size()) ? k_whole_buffer
	                                                                     : now + ahead + size / buffer->frame_size();
	return &buffer->bytes[offset];
}

void unlock_sound_buffer(t_sound_buffer* buffer)
{
	t_device_lock lock;

	buffer->written_end = buffer->locked_end;
}

void play_sound_buffer(t_sound_buffer* buffer, bool loop)
{
	audio::render();
	settle(*buffer);

	t_device_lock lock;

	buffer->loops = loop;
	if (buffer->is_playing)
		return;
	buffer->is_playing = true;
	buffer->started = host::clock_unread();
	if (g_output == k_output_none)
		return;
	hear_from(*buffer, buffer->origin);
	if (!buffer->is_heard)
	{
		buffer->is_heard = true;
		g_heard.push_back(buffer);
	}
}

void stop_sound_buffer(t_sound_buffer* buffer)
{
	audio::render();
	settle(*buffer);
	if (!buffer->is_playing)
		return;

	t_device_lock lock;
	std::int64_t  now = frame_now(*buffer);
	std::int64_t  laps = now - now % buffer->frame_count();

	// It stands where it stopped, and the laps are counted from there again.
	buffer->is_playing = false;
	buffer->origin = now - laps;
	if (buffer->written_end != k_whole_buffer)
		buffer->written_end -= laps;
	if (buffer->is_heard)
		forget(*buffer);
}

bool sound_buffer_is_playing(t_sound_buffer* buffer)
{
	settle(*buffer);
	return buffer->is_playing;
}

i32 sound_buffer_position(t_sound_buffer* buffer)
{
	settle(*buffer);
	return frame_now(*buffer) % buffer->frame_count() * buffer->frame_size();
}

void set_sound_buffer_volume(t_sound_buffer* buffer, i32 volume)
{
	audio::render();

	t_device_lock lock;

	buffer->volume = volume;
	set_gains(*buffer);
}

void set_sound_buffer_balance(t_sound_buffer* buffer, i32 balance)
{
	audio::render();

	t_device_lock lock;

	buffer->balance = balance;
	set_gains(*buffer);
}

i32 sound_buffer_balance(t_sound_buffer* buffer)
{
	return buffer->balance;
}
}
