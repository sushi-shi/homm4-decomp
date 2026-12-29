// A picture in memory that can be drawn on.
#ifndef ABSTRACT_BITMAP_H
#define ABSTRACT_BITMAP_H

#include "pixel_24.h"
#include "pixel_32.h"
#include "screen_point.h"
#include "screen_rect.h"
#include "uncopyable.h"

#include <assert.h>

// The lines stand one below the other, the topmost first. A line may take more bytes than its
// pixels need.
//
// Evidence: the debug map has the small members among the classes, in this order for each type of
// pixel, but the destructor, get_rect, the constructors and init among the templates behind them;
// the asserts stand in front of line 128 there. In map_renderer the executable has the destructor
// for 8 bits behind the insert() of a t_vector_set, which is defined behind its class, too.
template <class t_pixel>
class t_abstract_bitmap : private t_uncopyable
{
public:
	t_pixel* get_data_ptr()
	{
		return m_data_ptr;
	}

	t_pixel const* get_data_ptr() const
	{
		return m_data_ptr;
	}

	int get_height() const
	{
		return m_height;
	}

	// The bytes from one line to the next.
	int get_pitch() const
	{
		return m_pitch;
	}

	int get_width() const
	{
		return m_width;
	}

	// The pixel one line, or a number of lines, below the given one.
	t_pixel* advance_line(t_pixel* ptr) const
	{
		return byte_increment(ptr, m_pitch);
	}

	t_pixel* advance_line(t_pixel* ptr, int count) const
	{
		return byte_increment(ptr, m_pitch * count);
	}

	t_pixel const* advance_line(t_pixel const* ptr) const
	{
		return byte_increment(ptr, m_pitch);
	}

	t_pixel const* advance_line(t_pixel const* ptr, int count) const
	{
		return byte_increment(ptr, m_pitch * count);
	}

	static t_pixel* byte_increment(t_pixel* ptr, int bytes)
	{
		return reinterpret_cast<t_pixel*>(reinterpret_cast<char*>(ptr) + bytes);
	}

	static t_pixel const* byte_increment(t_pixel const* ptr, int bytes)
	{
		return reinterpret_cast<t_pixel const*>(reinterpret_cast<char const*>(ptr) + bytes);
	}

	virtual ~t_abstract_bitmap() = 0;

	void          draw_to(t_abstract_bitmap<t_pixel>& dest) const;
	t_screen_rect get_rect() const;

protected:
	t_abstract_bitmap();
	t_abstract_bitmap(int width, int height, int pitch, t_pixel* data_ptr);

	void init(int width, int height, int pitch, t_pixel* data_ptr);

private:
	int      m_width;
	int      m_height;
	int      m_pitch;
	t_pixel* m_data_ptr;
};

template <class t_pixel>
t_abstract_bitmap<t_pixel>::~t_abstract_bitmap()
{
}

template <class t_pixel>
t_screen_rect t_abstract_bitmap<t_pixel>::get_rect() const
{
	return t_screen_rect(0, 0, m_width, m_height);
}

template <class t_pixel>
t_abstract_bitmap<t_pixel>::t_abstract_bitmap()
	: m_width(0), m_height(0), m_pitch(0), m_data_ptr(NULL)
{
}

template <class t_pixel>
t_abstract_bitmap<t_pixel>::t_abstract_bitmap(int width, int height, int pitch, t_pixel* data_ptr)
	: m_width(width), m_height(height), m_pitch(pitch), m_data_ptr(data_ptr)
{
	assert(width > 0);
	assert(height > 0);
	assert(pitch >= width * sizeof(t_pixel));
	assert(data_ptr != NULL);
}

template <class t_pixel>
void t_abstract_bitmap<t_pixel>::init(int width, int height, int pitch, t_pixel* data_ptr)
{
	assert(width > 0);
	assert(height > 0);
	assert(static_cast<unsigned int>(pitch) >= width * sizeof(t_pixel));
	assert(data_ptr != NULL);
	m_width = width;
	m_height = height;
	m_pitch = pitch;
	m_data_ptr = data_ptr;
}

// A picture that owns its pixels.
template <class t_pixel>
class t_memory_bitmap : public t_abstract_bitmap<t_pixel>
{
public:
	t_memory_bitmap();
	t_memory_bitmap(int width, int height);
	~t_memory_bitmap();

	void init(int width, int height);
};

template <class t_pixel>
t_memory_bitmap<t_pixel>::t_memory_bitmap()
{
}

template <class t_pixel>
t_memory_bitmap<t_pixel>::t_memory_bitmap(int width, int height)
{
	init(width, height);
}

template <class t_pixel>
t_memory_bitmap<t_pixel>::~t_memory_bitmap()
{
	delete[] get_data_ptr();
}

template <class t_pixel>
void t_memory_bitmap<t_pixel>::init(int width, int height)
{
	t_pixel* data = get_data_ptr();

	delete[] data;
	data = new t_pixel[width * height];
	t_abstract_bitmap<t_pixel>::init(width, height, width * sizeof(t_pixel), data);
}

// The rectangle has to lie in the bitmap.
void fill(t_abstract_bitmap<unsigned char>& bitmap, t_screen_rect const& rect, unsigned char value);
void fill(t_abstract_bitmap<unsigned short>& bitmap, t_screen_rect const& rect, unsigned short color);
void fill(t_abstract_bitmap<t_pixel_24>& bitmap, t_screen_rect const& rect, t_pixel_24 color);
void fill(t_abstract_bitmap<t_pixel_32>& bitmap, t_screen_rect const& rect, t_pixel_32 color);

// Mixes the color into what is there; an opacity of 15 covers it.
void fill(t_abstract_bitmap<unsigned short>& bitmap, t_screen_rect const& rect, unsigned short color, int opacity);

// Copies a part of the source and leaves out what does not fit into dest. The part
// has to lie in the source.
void draw(t_abstract_bitmap<unsigned short>& dest, t_screen_point const& dest_point,
          t_abstract_bitmap<unsigned short> const& source, t_screen_rect const& source_rect);

// Copy the whole picture to the origin of another.
//
// Evidence: the editor uses this for 16-bit pictures at 0x41c810, 0x41dbe0 and 0x499f90.
// In all three a member gives the call of the rectangle constructor inside get_rect and
// the same order of the arguments of draw. The name and which bitmap owns it are ours.
template <class t_pixel>
inline void t_abstract_bitmap<t_pixel>::draw_to(t_abstract_bitmap<t_pixel>& dest) const
{
	::draw(dest, t_screen_point(0, 0), *this, get_rect());
}

#endif
