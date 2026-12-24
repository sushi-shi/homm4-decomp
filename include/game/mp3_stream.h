// Samples that the decoder makes from the data of an MP3 file.
#ifndef MP3_STREAM_H
#define MP3_STREAM_H

#include "owned_ptr.h"
#include "sound.h"

// Where the decoder takes the compressed data from.
class t_mp3_data
{
public:
	virtual ~t_mp3_data();

	// Returns the number of bytes, 0 at the end.
	virtual long read(void* data, long size) = 0;
};

class t_mp3_stream : public t_sound_stream
{
public:
	// Takes the data over.
	t_mp3_stream(t_mp3_data* data, t_sound_header const& header);
	virtual ~t_mp3_stream();

	virtual int read(void* data, unsigned long size);

protected:
	t_owned_ptr<t_mp3_data> m_data;
	int                     m_stream; // of the decoder
};

#endif
