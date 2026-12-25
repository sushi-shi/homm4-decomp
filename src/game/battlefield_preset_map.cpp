#include "precompiled.h"

#include "battlefield_preset_map.h"

#include "owned_array.h"
#include "resource_traits.h"
#include "streambuf_operators.h"

char const t_resource_traits<t_battlefield_preset_map>::prefix[] = "battlefield_preset_map";
char const t_resource_traits<t_battlefield_preset_map>::extension[] = "bpm";

namespace
{
	// Never read: bitmap_raw.cpp has it, too, and uses it.
	unsigned short k_bitmap_24_version = 1;
	// Never read: write() has it.
	int const k_version = 1;
}

// Never called, and incomplete: tells of a picture which cells of an isometric map it covers.
// calculate_passability_map had three of them, one for each of its pictures.
class t_alpha_iterator
{
public:
	t_alpha_iterator(t_bitmap_layer_24 const& layer, t_screen_rect rect);
	~t_alpha_iterator();

	unsigned char get_pixel_alpha(int x, int y);
	// Whether all of a cell is covered, or nothing of it. The point is the corner of the rectangle
	// around the cell.
	bool is_iso_cell_alpha(int x, int y, int tile_height);
	bool is_iso_cell_invisible(int x, int y, int tile_height);

protected:
	bool        check_iso_cell(int x, int y, int tile_height, bool (*check)(unsigned char));
	static bool check_iso_cell_alpha(unsigned char alpha);
	static bool check_iso_cell_invisible(unsigned char alpha);
	void        clip_screen_point(t_screen_point& point);

	t_owned_array<unsigned char> m_alpha;
	int                          m_width;
	int                          m_height;
};

t_alpha_iterator::~t_alpha_iterator()
{
	m_alpha.reset();
}

bool t_alpha_iterator::check_iso_cell_invisible(unsigned char alpha)
{
	if (alpha == 0)
		return true;
	return false;
}

// Ours, not proven: the comparison.
bool t_alpha_iterator::check_iso_cell_alpha(unsigned char alpha)
{
	if (alpha == 255)
		return true;
	return false;
}

void t_alpha_iterator::clip_screen_point(t_screen_point& point)
{
	if (point.x < 0)
		point.x = 0;
	if (point.y < 0)
		point.y = 0;
	if (point.x >= m_width)
		point.x = m_width - 1;
	if (point.y >= m_height)
		point.y = m_height - 1;
}

unsigned char t_alpha_iterator::get_pixel_alpha(int x, int y)
{
	if (m_alpha.get() == 0)
		return 0;
	if (x < 0 || x >= m_width || y < 0 || y >= m_height)
		return 0;
	return m_alpha[y * m_width + x];
}

bool t_alpha_iterator::is_iso_cell_alpha(int x, int y, int tile_height)
{
	return check_iso_cell(x, y, tile_height, check_iso_cell_alpha);
}

bool t_alpha_iterator::is_iso_cell_invisible(int x, int y, int tile_height)
{
	return check_iso_cell(x, y, tile_height, check_iso_cell_invisible);
}

// Goes through the pixels of the cell line by line, first down to its middle and then on to its
// lower corner:
//
//           (x, y)  +     ..     +
//                       ......
//                     ..........
//                       ......
//                   +     ..     +
bool t_alpha_iterator::check_iso_cell(int x, int y, int tile_height, bool (*check)(unsigned char))
{
	int            tile_width = tile_height * 2;
	t_screen_point left;
	t_screen_point right;
	t_screen_point clipped_left;
	t_screen_point clipped_right;
	int            line;

	left.x = x + tile_width / 2;
	left.y = y;
	right.x = x + tile_width / 2;
	right.y = y;
	for (line = 0; line < tile_height / 2; line++)
	{
		clipped_left = left;
		clipped_right = right;
		clip_screen_point(clipped_left);
		clip_screen_point(clipped_right);

		int offset = clipped_left.y * m_width;

		for (int column = clipped_left.x; column < clipped_right.x; column++)
		{
			if (!check(m_alpha[offset + column]))
				return false;
		}
		left.x -= 2;
		right.x += 2;
		left.y++;
		right.y++;
	}

	left.x = x;
	left.y = y + tile_height / 2;
	right.x = x + tile_width;
	right.y = left.y;
	for (line = tile_height / 2; line < tile_height - 1; line++)
	{
		clipped_left = left;
		clipped_right = right;
		clip_screen_point(clipped_left);
		clip_screen_point(clipped_right);

		int offset = clipped_left.y * m_width;

		for (int column = clipped_left.x; column < clipped_right.x; column++)
		{
			if (!check(m_alpha[offset + column]))
				return false;
		}
		left.x += 2;
		right.x -= 2;
		left.y++;
		right.y++;
	}
	return true;
}

t_battlefield_preset_map::t_battlefield_preset_map()
{
	m_passability_map = new t_battlefield_passablity_map;
}

t_battlefield_preset_map::~t_battlefield_preset_map()
{
}

// Never called: makes the map of an empty battlefield of this size.
void t_battlefield_preset_map::initialize_passability_map(int size, int tile_height, t_screen_point const& view_size)
{
	m_passability_map = 0;
	m_passability_map = new t_battlefield_passablity_map(size, tile_height, view_size, 0);
}

// Never called.
void t_battlefield_preset_map::initialize_backdrop(t_bitmap_layer_24 const& layer)
{
	m_bitmap_group.resize(0);
	m_bitmap_group.push_back(layer);
}

bool t_battlefield_preset_map::read(std::streambuf& stream)
{
	int version = get<int>(stream);

	m_passability_map->read(stream, version);
	m_bitmap_group.read(stream);
	return true;
}

// Never called.
bool t_battlefield_preset_map::write(std::streambuf& stream) const
{
	put(stream, k_version);
	m_passability_map->write(stream, 0);
	m_bitmap_group.write(stream);
	return true;
}
