// Samples that the decoder makes from the data of an MP3 file.
#ifndef MP3_STREAM_H
#define MP3_STREAM_H

#include "fixed_ints.h"
#include "abstract_sound.h"
#include "owned_ptr.h"

// Where the decoder takes the compressed data from.
class t_mp3_data
{
public:
	virtual ~t_mp3_data();

	// Returns the number of bytes, 0 at the end.
	virtual i32 read(void* data, i32 size) = 0;
};

class t_mp3_stream : public t_sound_stream
{
public:
	// Takes the data over.
	t_mp3_stream(t_mp3_data* data, t_sound_header const& header);
	virtual ~t_mp3_stream();

	virtual i32 read(void* data, u32 size);

	static bool get_mp3_stream(t_mp3_stream* stream, t_sound_header const& header);
	static void initialize_miles();
	static bool intitialize_asi_interface();
	static bool is_asi_active();
	static bool is_miles_active();
	static void shutdown_asi_interface();
	static void shutdown_miles();

protected:
	t_owned_ptr<t_mp3_data> m_data;
	i32                    m_stream; // of the decoder, 0 without one

private:
	static long __stdcall stream_callback(unsigned long user, void* data, long size, long offset);

	static bool g_Miles_is_initialized;
	static bool g_ASI_is_intitalized;
};

#endif
