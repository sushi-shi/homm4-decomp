#include "precompiled.h"

#include "metatile_texture.h"

#include <algorithm>

#include "convert_16_bit.h"
#include "elements_of.h"
#include "resource_traits.h"
#include "streambuf_operators.h"
#include "va.h"

DATA(0x0098c830)
char const t_resource_traits<t_metatile_texture_24>::prefix[] = "terrain";
DATA(0x0098c838)
char const t_resource_traits<t_metatile_texture_24>::extension[] = "psd";

// Dead in retail (never called).
t_adventure_tile_texture::t_adventure_tile_texture(std::vector<unsigned char>& data,
                                                   int const (&offsets)[k_adventure_tile_width])
{
	set_data(data, offsets);
}

VA(0x00797050, 0x210)
bool t_adventure_tile_texture::read(std::streambuf& stream)
{
	std::vector<unsigned char> data;
	int                        offsets[k_adventure_tile_width];

	try
	{
		int size = get<int>(stream);

		data.resize(size);
		if (::read(stream, &data[0], size) != size)
			return false;
		for (int i = 0; i < k_adventure_tile_width; i++)
			offsets[i] = get<int>(stream);
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	data.swap(m_data);
	std::copy(offsets, offsets + k_adventure_tile_width, m_offsets);
	return true;
}

// Dead in retail (never called): only a tool that makes textures needs it.
bool t_adventure_tile_texture::write(std::streambuf& stream) const
{
	try
	{
		stream << m_data.size();
		if (::write(stream, &m_data[0], m_data.size()) != m_data.size())
			return false;
		for (int i = 0; i < k_adventure_tile_width; i++)
		{
			int offset = m_offsets[i];

			stream << offset;
		}
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

void t_adventure_tile_texture::set_data(std::vector<unsigned char>& data, int const (&offsets)[k_adventure_tile_width])
{
	data.swap(m_data);
	std::copy(offsets, offsets + k_adventure_tile_width, m_offsets);
}

VA(0x00797260, 0x150)
bool t_metatile_texture_24::read(std::streambuf& stream)
{
	int i;
	int size;

	for (i = 0; i < ELEMENTS_OF(m_tiles); i++)
	{
		if (!m_tiles[i].read(stream))
			return false;
	}
	stream >> size;
	m_palette.resize(size);
	if (::read(stream, m_palette.begin(), size * sizeof(t_pixel_24)) != size * sizeof(t_pixel_24))
		return false;
	return true;
}

// Dead in retail (never called).
bool t_metatile_texture_24::write(std::streambuf& stream) const
{
	for (int i = 0; i < ELEMENTS_OF(m_tiles); i++)
	{
		if (!m_tiles[i].write(stream))
			return false;
	}
	stream << m_palette.size();
	if (::write(stream, m_palette.begin(), m_palette.size() * sizeof(t_pixel_24)) != m_palette.size() * sizeof(t_pixel_24))
		return false;
	return true;
}

VA(0x007973b0, 0x1bb)
t_metatile_texture::t_metatile_texture(t_metatile_texture_24 const& other)
{
	copy_data(other);

	std::vector<t_pixel_24> const& palette = other.get_palette();

	m_palette.resize(palette.size());

	std::vector<t_pixel_24>::const_iterator  source = palette.begin();
	std::vector<unsigned short>::iterator    dest = m_palette.begin();

	while (source != palette.end())
		*dest++ = convert_to_16_bit(*source++);
}
