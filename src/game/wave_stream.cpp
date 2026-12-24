#include "precompiled.h"

#include "wave_stream.h"

#include <string.h>

#include "va.h"

VA(0x008cbb80, 0x47)
t_wave_stream::t_wave_stream(t_shared_array<char> const& data, int size)
	: m_data(data)
{
	m_position = 0;
	m_size = size;
}

VA(0x008cbc40, 0x41)
int t_wave_stream::read(void* data, unsigned long size)
{
	if (m_position + size > m_size)
		size = m_size - m_position;
	memcpy(data, m_data.get() + m_position, size);
	m_position += size;
	return size;
}
