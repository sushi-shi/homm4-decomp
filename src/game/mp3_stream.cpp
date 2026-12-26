#include "precompiled.h"

#include "mp3_stream.h"

#include <Mss.h>

namespace
{
	DATA_AT(0x00ac005c)
	ASI_ERROR ASI_error;
	DATA_AT(0x00ac0058)
	ASI_STREAM_OPEN ASI_stream_open;
	DATA_AT(0x00ac0054)
	ASI_STREAM_PROCESS ASI_stream_process;
	DATA_AT(0x00ac0050)
	ASI_STREAM_SEEK ASI_stream_seek;
	DATA_AT(0x00ac004c)
	ASI_STREAM_CLOSE ASI_stream_close;
	DATA_AT(0x00ac0048)
	ASI_STREAM_ATTRIBUTE ASI_stream_attribute;
	DATA_AT(0x00ac0044)
	ASI_STREAM_SET_PREFERENCE ASI_stream_set_preference;

	DATA_AT(0x00ac0040)
	HPROVIDER mp3_decoder;

	DATA_AT(0x00ac003c)
	HATTRIB request_rate_function;
	DATA_AT(0x00ac0038)
	HATTRIB request_sample_bits_function;
	DATA_AT(0x00ac0034)
	HATTRIB request_channels_function;
	DATA_AT(0x00ac0030)
	HATTRIB request_layer_function;

	DATA_AT(0x00a73ee8)
	RIB_INTERFACE_ENTRY ASICODEC[] = {
		FN(ASI_error),
	};

	DATA_AT(0x00a73ef8)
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

// Dead in retail (never used). The name is ours.
//
// Evidence: every release from 1.0 on has one byte here that nothing refers to, in front of the two
// flags of the class. All three lie behind the function pointers, so they were written with
// `= false`, in this order. The map of the debug build does not list this one, so it was static.
DATA_AT(0x00ac0060)
static bool g_is_initialized = false;
DATA_AT(0x00ac0061)
bool t_mp3_stream::g_ASI_is_intitalized = false;
DATA_AT(0x00ac0062)
bool t_mp3_stream::g_Miles_is_initialized = false;

VA(0x007a3db0, 0x7)
t_mp3_data::~t_mp3_data()
{
}

// Dead in retail (never called): intitialize_asi_interface does it itself. The folder is ours.
//
// Evidence: the debug build loads the import of AIL_set_redist_directory between those of
// AIL_startup and AIL_shutdown, the length and the calls of the function leave room for it here
// and nowhere else in the file, and the strings of the file are 8 bytes longer there, so the
// folder has 1 to 7 characters. The order of the import table shows that Complete names one
// more function of Miles, too.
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

VA(0x007a3de0, 0xd)
void t_mp3_stream::shutdown_asi_interface()
{
	g_ASI_is_intitalized = false;
	AIL_shutdown();
}

// Dead in retail (never called): the decoder is started by intitialize_asi_interface.
bool t_mp3_stream::is_miles_active()
{
	return g_Miles_is_initialized;
}

// Dead in retail (never called): shutdown_asi_interface shuts the library down.
void t_mp3_stream::shutdown_miles()
{
	if (g_Miles_is_initialized == true)
	{
		AIL_shutdown();
		g_Miles_is_initialized = false;
	}
}

VA(0x007a3df0, 0x2b)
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

VA(0x007a3e20, 0x16a)
t_mp3_stream::t_mp3_stream(t_mp3_data* data, t_sound_header const& header)
	: m_data(data)
{
	m_stream = 0;
	get_mp3_stream(this, header);
}

VA(0x007a3fb0, 0x6b)
t_mp3_stream::~t_mp3_stream()
{
	if (m_stream != 0 && is_asi_active())
		ASI_stream_close(m_stream);
}

VA(0x007a4020, 0x2a)
int t_mp3_stream::read(void* data, unsigned long size)
{
	if (m_stream == 0 || !is_asi_active())
		return 0;
	return ASI_stream_process(m_stream, data, size);
}
