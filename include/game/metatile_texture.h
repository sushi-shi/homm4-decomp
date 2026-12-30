// The pictures of the ground of the adventure map.
//
// A picture of a terrain or a road covers a metatile: 10 by 10 tiles, 640 by 320 pixels. Each of
// its tiles is a diamond of 64 by 32 pixels. A tile keeps only the rows inside of the diamond,
// column after column. A column is made of runs: the first is transparent and only its length is
// stored, the next has a length and that many pixels, and so on in turns.
//
//     +---+---+-----------+---+---+-------+----
//     | 2 | 5 | p p p p p | 1 | 3 | p p p | ...   two rows without, five with a pixel, ...
//     +---+---+-----------+---+---+-------+----
//
// Each length is one byte and so is p, the index of a color in m_palette.
#ifndef METATILE_TEXTURE_H
#define METATILE_TEXTURE_H

#include <assert.h>

#include <streambuf>
#include <vector>

#include "map_point_2d.h"
#include "pixel_24.h"
#include "resource_traits.h"
#include "tile_size.h"
#include "uncopyable.h"

int const k_metatile_texture_full_size = 10;

// The size of the picture of a metatile in pixels. Dead in retail (never used).
static t_screen_point const k_metatile_size(k_adventure_tile_width * k_metatile_texture_full_size,
                                            k_adventure_tile_height * k_metatile_texture_full_size);

// Evidence: the destructor stands at the place of the class in the debug build, in front of
// copy_data of the class behind it. So it is written out.
class t_adventure_tile_texture
{
public:
	t_adventure_tile_texture()
	{
	}
	t_adventure_tile_texture(std::vector<unsigned char>& data, int const (&offsets)[k_adventure_tile_width]);
	~t_adventure_tile_texture()
	{
	}

	// The first run of the column.
	unsigned char const* get_column_ptr(int column) const
	{
		assert(column >= 0 && column < k_adventure_tile_width);
		return &m_data[m_offsets[column]];
	}
	bool read(std::streambuf& stream);
	// Takes the pixels out of the vector.
	void set_data(std::vector<unsigned char>& data, int const (&offsets)[k_adventure_tile_width]);
	bool write(std::streambuf& stream) const;

protected:
	int                        m_offsets[k_adventure_tile_width];
	std::vector<unsigned char> m_data;
}; // SIZE(t_adventure_tile_texture, 0x110)

class t_metatile_texture_base : private t_uncopyable
{
public:
	t_adventure_tile_texture const& get_adventure_tile_texture(t_map_point_2d const& pos) const
	{
		assert(pos.row >= 0 && pos.row < k_metatile_texture_full_size);
		assert(pos.column >= 0 && pos.column < k_metatile_texture_full_size);
		return m_tiles[pos.column * k_metatile_texture_full_size + pos.row];
	}

protected:
	t_metatile_texture_base()
	{
	}
	void copy_data(t_metatile_texture_base const& other)
	{
		for (int i = 0; i < k_metatile_texture_full_size * k_metatile_texture_full_size; i++)
			m_tiles[i] = other.m_tiles[i];
	}

	t_adventure_tile_texture m_tiles[k_metatile_texture_full_size * k_metatile_texture_full_size];
}; // SIZE(t_metatile_texture_base, 0x6a40)

// A picture as its file has it.
class t_metatile_texture_24 : public t_metatile_texture_base
{
public:
	std::vector<t_pixel_24> const& get_palette() const
	{
		return m_palette;
	}
	bool read(std::streambuf& stream);
	bool write(std::streambuf& stream) const;

protected:
	std::vector<t_pixel_24> m_palette;
};

template <>
class t_resource_traits<t_metatile_texture_24>
{
public:
	static char const prefix[];
	static char const extension[];
};

// A picture in the colors of the screen.
class t_metatile_texture : public t_metatile_texture_base
{
public:
	t_metatile_texture(t_metatile_texture_24 const& other);

	unsigned short const* get_palette() const
	{
		return m_palette.begin();
	}

protected:
	std::vector<unsigned short> m_palette;
}; // SIZE(t_metatile_texture, 0x6a50)

inline bool read(std::streambuf& stream, t_metatile_texture_24& texture)
{
	return texture.read(stream);
}

#endif
