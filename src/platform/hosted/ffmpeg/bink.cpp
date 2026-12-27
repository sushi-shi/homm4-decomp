// The decoder of film.h: FFmpeg's reader and decoders of Bink, where the original has binkw32.dll.
//
//     header   "BIK" version | size - 8 | frames | largest frame | frames | width | height | rate | rate divisor | ...
//
// The numbers that the game asks for come from the header itself, as Bink reports them; everything else is
// FFmpeg's.
#include "../film.h"

#include "../host.h"

#include "platform/notice.h"

#include "library.h"

extern "C"
{
#include <libavformat/avformat.h>
}

#include <algorithm>
#include <cmath>
#include <cstring>

namespace platform::film
{
namespace
{
	i32 const k_header_size = 36;
	i32 const k_read_size = 32768;

	// The film's bytes: a part of the game's file, from where it stood.
	struct t_source
	{
		FILE*        file;
		i32         start;
		std::int64_t size;
		std::int64_t position;
	};

	i32 read_source(void* opaque, std::uint8_t* bytes, i32 size)
	{
		t_source& source = *static_cast<t_source*>(opaque);

		size = std::min<std::int64_t>(size, source.size - source.position);
		if (size <= 0)
			return AVERROR_EOF;
		fseek(source.file, source.start + source.position, SEEK_SET);

		std::size_t read = fread(bytes, 1, size, source.file);

		if (read == 0)
			return AVERROR_EOF;
		source.position += read;
		return read;
	}

	std::int64_t seek_source(void* opaque, std::int64_t offset, i32 whence)
	{
		t_source& source = *static_cast<t_source*>(opaque);

		switch (whence & ~AVSEEK_FORCE)
		{
		case AVSEEK_SIZE:
			return source.size;
		case SEEK_SET:
			source.position = offset;
			break;
		case SEEK_CUR:
			source.position += offset;
			break;
		case SEEK_END:
			source.position = source.size + offset;
			break;
		}
		return source.position;
	}

	// FFmpeg's reader of the file, with the bytes that it reads through.
	struct t_close_reader
	{
		void operator()(AVFormatContext* reader) const
		{
			AVIOContext* bytes = reader->pb;

			avformat_close_input(&reader);
			av_freep(&bytes->buffer);
			avio_context_free(&bytes);
		}
	};

	std::uint32_t little_32(std::uint8_t const* bytes)
	{
		return bytes[0] | bytes[1] << 8 | bytes[2] << 16 | static_cast<std::uint32_t>(bytes[3]) << 24;
	}
}

struct t_decoder::t_state
{
	t_source                                         source;
	std::unique_ptr<AVFormatContext, t_close_reader> reader;
	ffmpeg::t_codec                                  pictures;
	ffmpeg::t_codec                                  sound;
	i32                                              picture_stream = -1;
	i32                                              sound_stream = -1;
	ffmpeg::t_packet                                 packet;
	ffmpeg::t_frame                                  decoded;
	ffmpeg::t_frame                                  shown;
	t_format                                         format;
	t_picture                                        picture;
	// The number of the picture that was asked for last, from 1; 0 before the first.
	i32 picture_number = 0;

	// The samples of a piece of the sound track, as 16 bits, the channels in turn.
	void decode_sound(std::vector<std::int16_t>& samples)
	{
		if (avcodec_send_packet(sound.get(), packet.get()) != 0)
		{
			report("film sound", "a piece of %d bytes before picture %d does not decode", packet->size, picture_number);
			return;
		}
		while (avcodec_receive_frame(sound.get(), decoded.get()) == 0)
		{
			// One of Bink's two sound codecs gives the channels one after the other, the other in turn.
			bool        in_turn = !av_sample_fmt_is_planar(static_cast<AVSampleFormat>(decoded->format));
			i32         channels = format.sound_channels;
			std::size_t size = samples.size();

			samples.resize(size + decoded->nb_samples * channels);
			for (i32 channel = 0; channel < channels; channel++)
			{
				float const* values = reinterpret_cast<float const*>(decoded->extended_data[in_turn ? 0 : channel]);

				for (i32 i = 0; i < decoded->nb_samples; i++)
				{
					float value = in_turn ? values[i * channels + channel] : values[i];

					samples[size + i * channels + channel] = std::clamp<i32>(static_cast<i32>(std::lrintf(value * 32768.0f)), -32768, 32767);
				}
			}
			av_frame_unref(decoded.get());
		}
	}

	void start_again()
	{
		av_seek_frame(reader.get(), picture_stream, 0, AVSEEK_FLAG_BACKWARD);
		avcodec_flush_buffers(pictures.get());
		if (sound != nullptr)
			avcodec_flush_buffers(sound.get());
		picture_number = 0;
	}
};

std::unique_ptr<t_decoder> t_decoder::open(FILE* file, std::optional<i32> sound_track)
{
	ffmpeg::send_errors_to_log();

	std::unique_ptr<t_state> state(new t_state);
	std::uint8_t             header[k_header_size];
	i32                     start = ftell(file);

	if (fread(header, 1, sizeof(header), file) != sizeof(header) || memcmp(header, "BIK", 3) != 0)
	{
		report("film", "no Bink film at byte %ld of its file", start);
		return nullptr;
	}
	state->source = { file, start, static_cast<std::int64_t>(little_32(header + 4)) + 8, 0 };
	state->format = {};
	state->format.frame_count = little_32(header + 8);
	state->format.width = little_32(header + 20);
	state->format.height = little_32(header + 24);
	state->format.rate = little_32(header + 28);
	state->format.rate_divisor = little_32(header + 32);

	AVIOContext*     bytes = avio_alloc_context(static_cast<std::uint8_t*>(av_malloc(k_read_size)), k_read_size, 0,
                                             &state->source, read_source, nullptr, seek_source);
	AVFormatContext* reader = avformat_alloc_context();

	reader->pb = bytes;
	reader->flags |= AVFMT_FLAG_CUSTOM_IO;
	// A reader that does not open is given back by FFmpeg itself, but not its bytes.
	if (avformat_open_input(&reader, nullptr, av_find_input_format("bink"), nullptr) < 0)
	{
		av_freep(&bytes->buffer);
		avio_context_free(&bytes);
		report("film", "FFmpeg does not read the film at byte %ld of its file", start);
		return nullptr;
	}
	state->reader.reset(reader);
	for (u32 i = 0; i < reader->nb_streams; i++)
	{
		AVStream const* stream = reader->streams[i];

		if (stream->codecpar->codec_type == AVMEDIA_TYPE_VIDEO && state->picture_stream < 0)
			state->picture_stream = i;
		if (stream->codecpar->codec_type == AVMEDIA_TYPE_AUDIO && state->sound_stream < 0
      && (!sound_track || stream->id == *sound_track))
			state->sound_stream = i;
	}
	if (state->picture_stream < 0)
	{
		report("film", "the film at byte %ld of its file has no pictures", start);
		return nullptr;
	}

	AVCodecParameters const* parameters = reader->streams[state->picture_stream]->codecpar;

	state->pictures = ffmpeg::open_decoder(avcodec_get_name(parameters->codec_id), parameters);
	if (state->pictures == nullptr)
	{
		report("film", "no decoder for the pictures of the film at byte %ld of its file", start);
		return nullptr;
	}
	if (state->sound_stream >= 0)
	{
		parameters = reader->streams[state->sound_stream]->codecpar;
		state->sound = ffmpeg::open_decoder(avcodec_get_name(parameters->codec_id), parameters);
		if (state->sound == nullptr)
		{
			report("film sound", "no decoder for the sound of the film at byte %ld of its file", start);
			state->sound_stream = -1;
		}
		else
		{
			state->format.sound_channels = parameters->ch_layout.nb_channels;
			state->format.samples_per_second = parameters->sample_rate;
		}
	}
	state->packet.reset(av_packet_alloc());
	state->decoded.reset(av_frame_alloc());
	state->shown.reset(av_frame_alloc());
	return std::unique_ptr<t_decoder>(new t_decoder(std::move(state)));
}

t_decoder::t_decoder(std::unique_ptr<t_state> state)
	: m_state(std::move(state))
{
}

t_decoder::~t_decoder()
{
}

t_format const& t_decoder::format() const
{
	return m_state->format;
}

t_picture const& t_decoder::picture() const
{
	return m_state->picture;
}

bool t_decoder::decode_picture(std::vector<std::int16_t>& sound)
{
	t_state& state = *m_state;

	if (state.picture_number == state.format.frame_count)
		state.start_again();
	state.picture_number++;
	for (;;)
	{
		if (av_read_frame(state.reader.get(), state.packet.get()) < 0)
		{
			report("film picture", "the film ends before picture %d of %d", state.picture_number, state.format.frame_count);
			return false;
		}
		if (state.packet->stream_index == state.sound_stream)
			state.decode_sound(sound);
		if (state.packet->stream_index == state.picture_stream)
			break;
		av_packet_unref(state.packet.get());
	}

	bool decoded = avcodec_send_packet(state.pictures.get(), state.packet.get()) == 0
	            && avcodec_receive_frame(state.pictures.get(), state.decoded.get()) == 0;

	av_packet_unref(state.packet.get());
	if (!decoded)
	{
		report("film picture", "picture %d of %d does not decode", state.picture_number, state.format.frame_count);
		return false;
	}

	AVFrame* shown = state.shown.get();

	av_frame_unref(shown);
	av_frame_move_ref(shown, state.decoded.get());
	state.picture.luminance = { shown->data[0], shown->linesize[0] };
	state.picture.blue_difference = { shown->data[1], shown->linesize[1] };
	state.picture.red_difference = { shown->data[2], shown->linesize[2] };
	return true;
}
}
