#include "precompiled.h"

#include "mp3_stream.h"

#include <Mss.h>

namespace
{
	ASI_ERROR ASI_error;
	ASI_STREAM_OPEN ASI_stream_open;
	ASI_STREAM_PROCESS ASI_stream_process;
	ASI_STREAM_SEEK ASI_stream_seek;
	ASI_STREAM_CLOSE ASI_stream_close;
	ASI_STREAM_ATTRIBUTE ASI_stream_attribute;
	ASI_STREAM_SET_PREFERENCE ASI_stream_set_preference;

	HPROVIDER mp3_decoder;

	HATTRIB request_rate_function;
	HATTRIB request_sample_bits_function;
	HATTRIB request_channels_function;
	HATTRIB request_layer_function;

	RIB_INTERFACE_ENTRY ASICODEC[] = {
		FN(ASI_error),
	};

	RIB_INTERFACE_ENTRY miles_function_table[] = {
		FN(ASI_stream_attribute),
		FN(ASI_stream_open),
		FN(ASI_stream_seek),
		FN(ASI_stream_close),
		FN(ASI_stream_process),
		FN(ASI_stream_set_preference),
		PR("Raw source sample rate", request_rate_function),
		PR("Raw source sample width", request_sample_bits_function),
		PR("Raw source channels", request_channels_function),
		PR("Layer", request_layer_function),
	};
}

// Unused.
static bool g_is_initialized = false;
bool t_mp3_stream::g_ASI_is_intitalized = false;
bool t_mp3_stream::g_Miles_is_initialized = false;

t_mp3_data::~t_mp3_data()
{
}

// Never called: intitialize_asi_interface does it itself.
void t_mp3_stream::initialize_miles()
{
	if (!g_Miles_is_initialized)
	{
		AIL_set_redist_directory(".");
		AIL_startup();
		g_Miles_is_initialized = true;
	}
}

bool t_mp3_stream::is_asi_active()
{
	return g_ASI_is_intitalized;
}

void t_mp3_stream::shutdown_asi_interface()
{
	g_ASI_is_intitalized = false;
	AIL_shutdown();
}

// Never called: the decoder is started by intitialize_asi_interface.
bool t_mp3_stream::is_miles_active()
{
	return g_Miles_is_initialized;
}

// Never called: shutdown_asi_interface shuts the library down.
void t_mp3_stream::shutdown_miles()
{
	if (g_Miles_is_initialized == true)
	{
		AIL_shutdown();
		g_Miles_is_initialized = false;
	}
}

long __stdcall t_mp3_stream::stream_callback(unsigned long user, void* data, long size, long offset)
{
	t_mp3_stream* stream = reinterpret_cast<t_mp3_stream*>(user);

	if (offset != -1 && offset != 0)
		return 0;
	return stream->m_data->read(data, size);
}

bool t_mp3_stream::intitialize_asi_interface()
{
	if (g_Miles_is_initialized == true)
	{
		if (mp3_decoder == 0)
			return false;
		return true;
	}

	g_Miles_is_initialized = true;
	AIL_startup();
	mp3_decoder = RIB_find_files_provider("ASI codec", "Input file types", "a.mp3", "Output file types", "a.raw");
	if (mp3_decoder == 0)
		return false;
	RIB_request(mp3_decoder, "ASI codec", ASICODEC);
	RIB_request(mp3_decoder, "ASI stream", miles_function_table);
	g_ASI_is_intitalized = true;
	return true;
}

bool t_mp3_stream::get_mp3_stream(t_mp3_stream* stream, t_sound_header const& header)
{
	if (!intitialize_asi_interface())
		return false;

	HASISTREAM asi_stream = ASI_stream_open(reinterpret_cast<unsigned long>(stream), stream_callback, 0);

	if (asi_stream == 0)
		return false;

	int layer = 3;
	int sample_rate = header.get_samples_per_second();
	int sample_bits = header.get_bits_per_sample();
	int channels = header.get_channels();

	ASI_stream_set_preference(asi_stream, request_layer_function, &layer);
	ASI_stream_set_preference(asi_stream, request_rate_function, &sample_rate);
	ASI_stream_set_preference(asi_stream, request_sample_bits_function, &sample_bits);
	ASI_stream_set_preference(asi_stream, request_channels_function, &channels);
	stream->m_stream = asi_stream;
	return true;
}

t_mp3_stream::t_mp3_stream(t_mp3_data* data, t_sound_header const& header)
	: m_data(data)
{
	m_stream = 0;
	get_mp3_stream(this, header);
}

t_mp3_stream::~t_mp3_stream()
{
	if (m_stream != 0 && is_asi_active())
		ASI_stream_close(m_stream);
}

int t_mp3_stream::read(void* data, unsigned long size)
{
	if (m_stream == 0 || !is_asi_active())
		return 0;
	return ASI_stream_process(m_stream, data, size);
}
