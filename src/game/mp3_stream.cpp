#include "precompiled.h"

#include "mp3_stream.h"

#include "platform/sound.h"

bool t_mp3_stream::g_ASI_is_intitalized = false;
bool t_mp3_stream::g_Miles_is_initialized = false;

t_mp3_data::~t_mp3_data()
{
}

bool t_mp3_stream::is_asi_active()
{
	return g_ASI_is_intitalized;
}

void t_mp3_stream::shutdown_asi_interface()
{
	g_ASI_is_intitalized = false;
}

int t_mp3_stream::stream_callback(void* user, void* data, int size)
{
	t_mp3_stream* stream = static_cast<t_mp3_stream*>(user);

	return stream->m_data->read(data, size);
}

// The original starts the Miles Sound System here and looks for its decoder of MP3 data. Once the sounds were
// shut down, it finds the system started and does not start the decoder again.
bool t_mp3_stream::intitialize_asi_interface()
{
	if (g_Miles_is_initialized == true)
		return true;

	g_Miles_is_initialized = true;
	g_ASI_is_intitalized = true;
	return true;
}

// Retail bug: the original asks the decoder for the format of the header by the names "Raw source sample
// rate", "Raw source sample width", "Raw source channels" and "Layer". The decoder of the Miles Sound System has
// no such names (its own are "Requested sample rate", "Requested bit width" and "Requested # of channels"), so it
// gives the samples as the data hold them, and so does the platform's. sound.Dialogue.View_World holds one
// channel under a header that says two, and plays twice as fast.
bool t_mp3_stream::get_mp3_stream(t_mp3_stream* stream, t_sound_header const& header)
{
	if (!intitialize_asi_interface())
		return false;

	platform::t_mp3_decoder* asi_stream = platform::open_mp3_decoder(stream_callback, stream);

	if (asi_stream == 0)
		return false;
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
		platform::close_mp3_decoder(m_stream);
}

int t_mp3_stream::read(void* data, u32 size)
{
	if (m_stream == 0 || !is_asi_active())
		return 0;
	return platform::decode_mp3(m_stream, data, size);
}
