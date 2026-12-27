// Samples that lie in the memory.
#ifndef WAVE_STREAM_H
#define WAVE_STREAM_H

#include "fixed_ints.h"
#include "abstract_sound.h"
#include "shared_array.h"

class t_wave_stream : public t_sound_stream
{
public:
	t_wave_stream(t_shared_array<char> const& data, i32 size);

	virtual i32 read(void* data, u32 size);

protected:
	i32                  m_position;
	i32                  m_size;
	t_shared_array<char> m_data;
};

#endif
