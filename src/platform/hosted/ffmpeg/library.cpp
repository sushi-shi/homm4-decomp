#include "library.h"

#include "../host.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace platform::ffmpeg
{
namespace
{
	void log_error(void*, i32 level, char const* format, va_list arguments)
	{
		if (level > AV_LOG_ERROR)
			return;

		char line[512];

		vsnprintf(line, sizeof(line), format, arguments);
		line[strcspn(line, "\n")] = 0;
		host::log("FFmpeg: %s", line);
	}
}

t_codec open_decoder(char const* name, AVCodecParameters const* parameters)
{
	AVCodec const* decoder = avcodec_find_decoder_by_name(name);

	if (decoder == nullptr)
	{
		host::log("this FFmpeg has no decoder %s", name);
		return nullptr;
	}

	t_codec codec(avcodec_alloc_context3(decoder));

	if (parameters != nullptr)
		avcodec_parameters_to_context(codec.get(), parameters);
	codec->thread_count = 1;
	if (avcodec_open2(codec.get(), decoder, nullptr) < 0)
	{
		host::log("FFmpeg's decoder %s does not start", name);
		return nullptr;
	}
	return codec;
}

void send_errors_to_log()
{
	av_log_set_callback(log_error);
}
}
