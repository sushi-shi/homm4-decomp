// The decoder of MP3 data of platform/sound.h: FFmpeg's, where the original has the one of the Miles Sound System.
//
//     data     | ID3 tag | frame | frame | ... | frame | tag |
//     frame    | header: 4 bytes | samples of 1152 moments, packed |
//
// The header of a frame gives its length. Each frame goes to FFmpeg as it is and comes back as 1152 samples for
// each channel (576 in the files of half the rate). What is no frame is passed over: the tags that music programs
// write in front and behind.
//
// FFmpeg has two MP3 decoders. This is the one that computes in integers ("mp3"), which gives the same samples on
// every system; the other uses the processor's own arithmetic where it has some.
#include "platform/sound.h"

#include "platform/notice.h"

#include "library.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace
{
	int const k_header_size = 4;
	int const k_tag_header_size = 10;

	// The length of the frame that these four bytes start, in bytes, or 0 if they are no header of MPEG audio
	// layer 3.
	//
	//     11111111 111vvll. bbbbrrp. ........     v version, l layer, b bit rate, r sample rate, p one byte more
	int frame_length(std::uint8_t const* header)
	{
		static int const version_1_rates[16] = { 0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 0 };
		static int const version_2_rates[16] = { 0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160, 0 };
		static int const sample_rates[4] = { 44100, 48000, 32000, 0 };
		int const        k_version_1 = 3;
		int const        k_version_2 = 2;
		int const        k_no_version = 1;
		int const        k_layer_3 = 1;

		int version = header[1] >> 3 & 3;
		int layer = header[1] >> 1 & 3;
		int bit_rate = (version == k_version_1 ? version_1_rates : version_2_rates)[header[2] >> 4];
		int sample_rate = sample_rates[header[2] >> 2 & 3];
		int padding = header[2] >> 1 & 1;

		if (header[0] != 0xff || (header[1] & 0xe0) != 0xe0 || version == k_no_version || layer != k_layer_3
		    || bit_rate == 0 || sample_rate == 0)
			return 0;
		if (version == k_version_1)
			return 144000 * bit_rate / sample_rate + padding;
		// Half the rate (version 2) or a quarter of it (2.5), and half as many samples in a frame.
		return 72000 * bit_rate / (sample_rate >> (version == k_version_2 ? 1 : 2)) + padding;
	}

	// Two frames of one sound agree in version, layer and sample rate. A header that does not agree with the
	// first one is a chance likeness inside a tag.
	bool same_sound(std::uint8_t const* header, std::uint8_t const* first_header)
	{
		return header[1] == first_header[1] && (header[2] & 0x0c) == (first_header[2] & 0x0c);
	}
}

struct platform::t_mp3_decoder
{
	t_mp3_reader reader;
	void*        user;

	ffmpeg::t_codec  codec;
	ffmpeg::t_packet packet;
	ffmpeg::t_frame  frame;

	// The data that were read and not decoded yet, from `next` on.
	std::vector<std::uint8_t> data;
	std::size_t               next = 0;
	bool                      reader_ended = false;
	bool                      has_first_header = false;
	std::uint8_t              first_header[k_header_size];

	// The samples that were decoded and not given yet, from `given` on.
	std::vector<std::int16_t> samples;
	std::size_t               given = 0;

	// True if `count` bytes from `next` on are there.
	bool have(std::size_t count)
	{
		while (data.size() - next < count && !reader_ended)
		{
			std::size_t const k_piece = 16384;
			std::size_t       size = data.size();

			if (next > k_piece)
			{
				data.erase(data.begin(), data.begin() + next);
				size -= next;
				next = 0;
			}
			data.resize(size + k_piece);

			long read = reader(user, &data[size], k_piece);

			data.resize(size + (read > 0 ? read : 0));
			reader_ended = read <= 0;
		}
		return data.size() - next >= count;
	}

	// A tag in front of the frames: "ID3", a version, flags, and its length in four bytes of seven bits each.
	void skip_leading_tag()
	{
		if (!have(k_tag_header_size) || memcmp(&data[next], "ID3", 3) != 0)
			return;

		std::uint8_t const* size = &data[next + 6];
		std::size_t         length = k_tag_header_size + (size[0] << 21 | size[1] << 14 | size[2] << 7 | size[3]);

		have(length);
		next += length < data.size() - next ? length : data.size() - next;
	}

	// Decodes the next frame into `samples`. False at the end of the data.
	bool decode_frame()
	{
		samples.clear();
		given = 0;
		for (;;)
		{
			if (!have(k_header_size))
				return false;

			std::uint8_t const* header = &data[next];
			int                 length = frame_length(header);

			if (length == 0 || (has_first_header && !same_sound(header, first_header)))
			{
				++next;
				continue;
			}
			if (!have(length))
			{
				report("MP3 data", "the last frame has %zu of %d bytes", data.size() - next, length);
				next = data.size();
				return false;
			}
			memcpy(first_header, &data[next], k_header_size);
			has_first_header = true;
			av_new_packet(packet.get(), length);
			memcpy(packet->data, &data[next], length);
			next += length;

			int  channels = (first_header[3] >> 6) == 3 ? 1 : 2;
			int  frame_samples = (first_header[1] >> 3 & 3) == 3 ? 1152 : 576;
			bool decoded = avcodec_send_packet(codec.get(), packet.get()) == 0
			            && avcodec_receive_frame(codec.get(), frame.get()) == 0;

			av_packet_unref(packet.get());
			// A frame that does not decode is as long as the others, and silent.
			samples.assign(frame_samples * channels, 0);
			if (!decoded)
			{
				report("MP3 frame", "a frame of %d bytes does not decode", length);
				return true;
			}
			for (int channel = 0; channel < channels; channel++)
			{
				std::int16_t const* decoded_samples = reinterpret_cast<std::int16_t const*>(frame->extended_data[channel]);

				for (int i = 0; i < frame->nb_samples; i++)
					samples[i * channels + channel] = decoded_samples[i];
			}
			return true;
		}
	}
};

namespace platform
{
	t_mp3_decoder* open_mp3_decoder(t_mp3_reader reader, void* user)
	{
		ffmpeg::send_errors_to_log();

		ffmpeg::t_codec codec = ffmpeg::open_decoder("mp3");

		if (codec == nullptr)
		{
			report("MP3 decoder", "FFmpeg's does not start");
			return nullptr;
		}

		t_mp3_decoder* decoder = new t_mp3_decoder;

		decoder->reader = reader;
		decoder->user = user;
		decoder->codec = std::move(codec);
		decoder->packet.reset(av_packet_alloc());
		decoder->frame.reset(av_frame_alloc());
		decoder->skip_leading_tag();
		return decoder;
	}

	int decode_mp3(t_mp3_decoder* decoder, void* data, int size)
	{
		char* bytes = static_cast<char*>(data);
		int   filled = 0;

		while (filled < size)
		{
			if (decoder->given == decoder->samples.size() && !decoder->decode_frame())
				break;

			std::size_t left = (decoder->samples.size() - decoder->given) * sizeof(std::int16_t);
			// A caller that asks for an odd number of bytes gets one less.
			std::size_t count = (left < static_cast<std::size_t>(size - filled) ? left : size - filled)
			                  / sizeof(std::int16_t);

			if (count == 0)
				break;
			memcpy(bytes + filled, &decoder->samples[decoder->given], count * sizeof(std::int16_t));
			decoder->given += count;
			filled += count * sizeof(std::int16_t);
		}
		return filled;
	}

	void close_mp3_decoder(t_mp3_decoder* decoder)
	{
		delete decoder;
	}
}
