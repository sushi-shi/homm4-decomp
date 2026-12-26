// Samples that lie in the memory.
#ifndef WAVE_STREAM_H
#define WAVE_STREAM_H

#include "abstract_sound.h"
#include "shared_array.h"

class t_wave_stream : public t_sound_stream
{
public:
	t_wave_stream(t_shared_array<char> const& data, int size);

	virtual int read(void* data, unsigned long size);

protected:
	int                  m_position;
	int                  m_size;
	t_shared_array<char> m_data;
}; // SIZE(t_wave_stream, 0x1c)

#endif
