// What the two users of FFmpeg share: its objects, given back when their owner goes, and where its errors go. Only
// the files of this folder include FFmpeg.
#ifndef PLATFORM_HOSTED_FFMPEG_LIBRARY_H
#define PLATFORM_HOSTED_FFMPEG_LIBRARY_H

extern "C"
{
#include <libavcodec/avcodec.h>
}

#include <memory>

namespace platform::ffmpeg
{
	struct t_release
	{
		void operator()(AVCodecContext* codec) const
		{
			avcodec_free_context(&codec);
		}
		void operator()(AVPacket* packet) const
		{
			av_packet_free(&packet);
		}
		void operator()(AVFrame* frame) const
		{
			av_frame_free(&frame);
		}
	};

	using t_codec = std::unique_ptr<AVCodecContext, t_release>;
	using t_packet = std::unique_ptr<AVPacket, t_release>;
	using t_frame = std::unique_ptr<AVFrame, t_release>;

	// A decoder by FFmpeg's name for it, started with the parameters of a stream if there are any. It decodes in the
	// caller's thread, one frame for each packet.
	t_codec open_decoder(char const* name, AVCodecParameters const* parameters = nullptr);

	// FFmpeg's errors go to the log, its remarks nowhere. Called before its first use.
	void send_errors_to_log();
}

#endif
