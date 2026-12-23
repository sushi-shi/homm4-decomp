#include "precompiled.h"

#include "sound.h"

#include "streambuf_operators.h"
#include "va.h"

VA(0x0085b6a0, 0x1e)
t_sound_header::t_sound_header()
{
	m_bits_per_sample = 0;
	m_channels = 0;
	m_samples_per_second = 0;
	m_size = 0;
	m_unknown_c = 1;
}

// A version of 16 bits, then the numbers. The game knows version 0 only.
VA(0x0085b6c0, 0x15c)
bool t_sound_header::read(std::streambuf& stream)
{
	int version = get<unsigned short>(stream);

	if (version > 0)
		return false;
	m_bits_per_sample = get<unsigned char>(stream);
	m_channels = get<unsigned char>(stream);
	m_samples_per_second = get<int>(stream);
	m_size = get<int>(stream);
	m_unknown_c = get<unsigned short>(stream);
	return true;
}
