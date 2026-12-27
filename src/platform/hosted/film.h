// A Bink film as its decoder gives it: one picture after another as luminance and two colour differences, and the
// samples of its sound track. movie.cpp shows the pictures at their time, in the game's pixels, and plays the sound;
// ffmpeg/bink.cpp reads and decodes the file. Only the platform library includes this.
//
//     file    | header | sound of 0.78 s, picture 1 | sound, picture 2 | ...
//
// The file has the sound of a picture in front of it, and three quarters of a second more from the start on. So a
// picture that is decoded brings the sound that plays with it and after it.
#ifndef PLATFORM_HOSTED_FILM_H
#define PLATFORM_HOSTED_FILM_H

#include <cstdint>
#include <cstdio>
#include <memory>
#include <optional>
#include <vector>

#include "fixed_ints.h"

namespace platform::film
{
	// One of the three parts of a picture. The rows are pitch bytes apart.
	struct t_plane
	{
		std::uint8_t const* data;
		i32                 pitch;
	};

	// The colour differences have half the width and half the height: one value for four pixels.
	struct t_picture
	{
		t_plane luminance;
		t_plane blue_difference;
		t_plane red_difference;
	};

	struct t_format
	{
		i32 width;
		i32 height;
		i32 frame_count;
		// Pictures a second, as two numbers of the file: 15 and 1.
		i32 rate;
		i32 rate_divisor;
		// 0 channels: the film is silent, or has no track of the wanted number.
		i32 sound_channels;
		i32 samples_per_second;
	};

	class t_decoder
	{
	public:
		// Null, with a report, if no Bink film starts where the file stands. The file stays the caller's and must
		// stay open as long as the decoder. With a number the sound is the track of that number, otherwise the
		// first.
		static std::unique_ptr<t_decoder> open(FILE* file, std::optional<i32> sound_track);
		~t_decoder();
		t_decoder(t_decoder const&) = delete;
		t_decoder& operator=(t_decoder const&) = delete;

		t_format const& format() const;

		// Decodes the next picture, after the last one the first again, and adds the sound that the file has in
		// front of it to `sound`: samples of 16 bits, those of two channels in turn. False, with a report, if the
		// picture does not decode; the one before it then stays.
		bool             decode_picture(std::vector<std::int16_t>& sound);
		t_picture const& picture() const;

	private:
		struct t_state;

		explicit t_decoder(std::unique_ptr<t_state> state);

		std::unique_ptr<t_state> m_state;
	};
}

#endif
