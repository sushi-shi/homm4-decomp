// The films of platform/movie.h: the pictures of a decoder (film.h) in the game's pixels, each when Bink would show
// it, and the film's sound as a buffer of the mixer (platform/sound.h).
//
// Time. A film's clock starts with its first picture, on the game's clock, and its sound starts with it. A picture
// is due when as many frame lengths have passed as pictures were decoded:
//
//     pictures   |1    |2    |3    |4    ...        one every 1000 * divisor / rate milliseconds
//     sound      |=================-----            = written to the buffer, - played next round
//                ^start                             the file has 0.78 s of sound more than pictures, from the start
//
// A film with sound that falls behind shows its pictures one after another until it has caught up, because the
// sound has played on. A silent film that is more than two pictures behind starts its clock again, as Bink does.
#include "platform/movie.h"

#include "film.h"
#include "host.h"

#include "platform/sound.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace
{
	struct t_release_sound
	{
		void operator()(platform::t_sound_buffer* buffer) const
		{
			platform::release_sound_buffer(buffer);
		}
	};

	// The sound's buffer holds four seconds and is written at most half of that ahead.
	i32 const k_buffer_seconds = 4;
	i32 const k_full_volume = 32768;
	i32 const k_silence = -10000;

	// A picture's luminance and colour differences as red, green and blue, with the arithmetic of binkw32.dll: each
	// term has 15 bits behind the point and is cut off towards zero, and the colour of a pixel is that of the nearest
	// of the half as many colour samples.
	struct t_colours
	{
		i32 luminance[256];
		i32 red_of_red_difference[256];
		i32 green_of_red_difference[256];
		i32 green_of_blue_difference[256];
		i32 blue_of_blue_difference[256];

		t_colours()
		{
			for (i32 i = 0; i < 256; i++)
			{
				luminance[i] = std::max(i - 16, 0) * 0x950a / 32768;
				red_of_red_difference[i] = (i - 128) * 0xcc4b / 32768;
				green_of_red_difference[i] = (i - 128) * 0x680f / 32768;
				green_of_blue_difference[i] = (i - 128) * 0x3225 / 32768;
				blue_of_blue_difference[i] = (i - 128) * 0x10235 / 32768;
			}
		}
	};

	// Five bits of red, six of green, five of blue.
	std::uint16_t pixel(i32 red, i32 green, i32 blue)
	{
		return std::clamp(red, 0, 255) >> 3 << 11 | std::clamp(green, 0, 255) >> 2 << 5 | std::clamp(blue, 0, 255) >> 3;
	}
}

struct platform::t_movie
{
	std::unique_ptr<film::t_decoder> decoder;
	// The picture that is decoded next, from 1, and how often the film came to its first picture again.
	i32  frame_number = 1;
	i32  rounds = 0;
	bool has_picture = false;
	// Whether the last picture decoded.
	bool is_changed = false;

	// The film's clock: it started at `start` on the game's clock, and `decoded` pictures were decoded since. A
	// pause moves the start on by its length.
	bool          has_started = false;
	std::uint32_t start = 0;
	std::int64_t  decoded = 0;
	bool          is_paused = false;
	std::uint32_t paused_at = 0;

	std::unique_ptr<t_sound_buffer, t_release_sound> sound;
	// What was decoded and not written to the buffer yet, and how many frames of sound were written or left out.
	std::vector<std::int16_t> samples;
	std::int64_t              written = 0;

	film::t_format const& format() const
	{
		return decoder->format();
	}

	std::uint32_t frame_length() const
	{
		return 1000 * format().rate_divisor / format().rate;
	}

	// Milliseconds since the film's clock started, without the pauses.
	std::uint32_t elapsed(std::uint32_t now) const
	{
		return (is_paused ? paused_at : now) - start;
	}

	void start_clock(std::uint32_t now)
	{
		has_started = true;
		start = now;
		decoded = 0;
	}

	// A round's sound lasts a few hundredths of a second longer than its pictures. What is over is cut off, so that
	// the next round's sound starts with its first picture.
	void end_round()
	{
		i32          channels = format().sound_channels;
		std::int64_t waiting = samples.size() / channels;
		std::int64_t end = static_cast<std::int64_t>(++rounds) * format().frame_count * format().rate_divisor
		                 * format().samples_per_second / format().rate;
		std::int64_t over = std::max<std::int64_t>(written + waiting - end, 0);
		std::int64_t cut = std::min(over, waiting);

		// What is in the buffer already is written over; it is well ahead of the place that plays.
		samples.resize((waiting - cut) * channels);
		written -= over - cut;
	}

	// Writes decoded sound into the buffer, as far ahead of the place that plays as half the buffer.
	void write_sound()
	{
		if (sound == nullptr || !has_started)
			return;

		i32          channels = format().sound_channels;
		i32          frame_size = channels * sizeof(std::int16_t);
		std::int64_t buffer_frames = k_buffer_seconds * format().samples_per_second;
		std::int64_t playing = static_cast<std::int64_t>(elapsed(host::clock_unread())) * format().samples_per_second / 1000;
		std::int64_t waiting = samples.size() / channels;
		// Sound that was decoded after its time is not heard: the film goes on with what belongs to now.
		std::int64_t late = std::clamp<std::int64_t>(playing - written, 0, waiting);
		std::int64_t count = std::clamp<std::int64_t>(playing + buffer_frames / 2 - written - late, 0, waiting - late);
		std::int16_t const* next = samples.data() + late * channels;

		written += late;
		for (std::int64_t left = count; left > 0;)
		{
			std::int64_t offset = written % buffer_frames;
			std::int64_t piece = std::min(left, buffer_frames - offset);

			memcpy(lock_sound_buffer(sound.get(), offset * frame_size, piece * frame_size), next, piece * frame_size);
			unlock_sound_buffer(sound.get());
			next += piece * channels;
			written += piece;
			left -= piece;
		}
		samples.erase(samples.begin(), samples.begin() + (late + count) * channels);
	}
};

namespace platform
{
	t_movie* open_movie(FILE* file, bool selects_sound_track, i32 sound_track)
	{
		std::unique_ptr<film::t_decoder> decoder
			= film::t_decoder::open(file, selects_sound_track ? std::optional<i32>(sound_track) : std::nullopt);

		if (decoder == nullptr)
			return nullptr;

		t_movie*              movie = new t_movie;
		film::t_format const& format = decoder->format();

		movie->decoder = std::move(decoder);
		if (format.sound_channels != 0)
			movie->sound.reset(create_sound_buffer(format.sound_channels, format.samples_per_second, 8 * sizeof(std::int16_t),
                                          k_buffer_seconds * format.samples_per_second * format.sound_channels
			                                           * sizeof(std::int16_t)));
		return movie;
	}

	void close_movie(t_movie* movie)
	{
		delete movie;
	}

	i32 movie_width(t_movie* movie)
	{
		return movie->format().width;
	}

	i32 movie_height(t_movie* movie)
	{
		return movie->format().height;
	}

	i32 movie_frame_count(t_movie* movie)
	{
		return movie->format().frame_count;
	}

	i32 movie_frame_number(t_movie* movie)
	{
		return movie->frame_number;
	}

	i32 movie_frame_rate(t_movie* movie)
	{
		return movie->format().rate;
	}

	bool movie_frame_is_early(t_movie* movie)
	{
		// Only this wait for a picture counts as a look at the clock, which moves a replay's clock on.
		std::uint32_t now = host::ticks();

		if (!movie->has_started)
			movie->start_clock(now);
		movie->write_sound();

		std::uint32_t due = movie->decoded * 1000 * movie->format().rate_divisor / movie->format().rate;
		std::uint32_t elapsed = movie->elapsed(now);

		if (movie->is_paused || elapsed < due)
			return true;
		if (movie->sound == nullptr && elapsed - due > 2 * movie->frame_length())
			movie->start_clock(now);
		return false;
	}

	void decode_movie_frame(t_movie* movie)
	{
		if (movie->sound != nullptr && movie->frame_number == 1 && movie->has_started)
			movie->end_round();
		movie->is_changed = movie->decoder->decode_picture(movie->samples);
		if (movie->is_changed)
			movie->has_picture = true;
		if (!movie->has_started)
		{
			movie->start_clock(host::clock_unread());
			if (movie->sound != nullptr)
			{
				movie->write_sound();
				play_sound_buffer(movie->sound.get(), true);
			}
		}
		movie->decoded++;
		movie->write_sound();
	}

	void copy_movie_frame(t_movie* movie, std::uint16_t* pixels, i32 pitch, i32 height)
	{
		static t_colours const colours;

		if (!movie->has_picture)
			return;

		film::t_picture const& picture = movie->decoder->picture();
		i32                    width = movie->format().width;

		height = std::min(height, movie->format().height);
		for (i32 y = 0; y < height; y++)
		{
			std::uint8_t const* luminance = picture.luminance.data + y * picture.luminance.pitch;
			std::uint8_t const* blue_difference = picture.blue_difference.data + y / 2 * picture.blue_difference.pitch;
			std::uint8_t const* red_difference = picture.red_difference.data + y / 2 * picture.red_difference.pitch;
			std::uint16_t*      row = reinterpret_cast<std::uint16_t*>(reinterpret_cast<char*>(pixels) + y * pitch);

			for (i32 x = 0; x < width; x++)
			{
				i32 light = colours.luminance[luminance[x]];
				i32 blue = blue_difference[x / 2];
				i32 red = red_difference[x / 2];

				row[x] = pixel(light + colours.red_of_red_difference[red],
                   light - colours.green_of_red_difference[red] - colours.green_of_blue_difference[blue],
                   light + colours.blue_of_blue_difference[blue]);
			}
		}
	}

	// FFmpeg's decoder does not say what a picture changed, so it is all of it.
	i32 movie_changed_rect_count(t_movie* movie)
	{
		return movie->is_changed ? 1 : 0;
	}

	t_movie_rect movie_changed_rect(t_movie* movie, i32)
	{
		return { 0, 0, movie->format().width, movie->format().height };
	}

	void next_movie_frame(t_movie* movie)
	{
		movie->frame_number = movie->frame_number < movie->format().frame_count ? movie->frame_number + 1 : 1;
	}

	void pause_movie(t_movie* movie, bool paused)
	{
		if (paused == movie->is_paused)
			return;

		std::uint32_t now = host::clock_unread();

		movie->is_paused = paused;
		if (paused)
			movie->paused_at = now;
		else
			movie->start += now - movie->paused_at;
		if (movie->sound == nullptr || !movie->has_started)
			return;
		if (paused)
			stop_sound_buffer(movie->sound.get());
		else
			play_sound_buffer(movie->sound.get(), true);
	}

	void set_movie_volume(t_movie* movie, i32 volume)
	{
		if (movie->sound == nullptr)
			return;
		set_sound_buffer_volume(movie->sound.get(),
                          volume <= 0 ? k_silence : std::lround(2000.0 * std::log10(volume / double(k_full_volume))));
	}
}
