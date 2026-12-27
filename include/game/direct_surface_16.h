// The surfaces that the windows are painted on: pictures of 16 bits in memory. On Windows they were surfaces of
// Direct Draw.
#ifndef DIRECT_SURFACE_16_H
#define DIRECT_SURFACE_16_H

#include "abstract_bitmap.h"
#include "screen_point.h"
#include "uncopyable.h"

class t_direct_surface_16 : private t_uncopyable
{
public:
	t_direct_surface_16(int width, int height);
	virtual ~t_direct_surface_16();

	t_abstract_bitmap<unsigned short>* get_surface()
	{
		return &m_surface;
	}
	int get_height() const
	{
		return m_height;
	}
	int get_width() const
	{
		return m_width;
	}

private:
	int                             m_width;
	int                             m_height;
	t_memory_bitmap<unsigned short> m_surface;
};

// Lets the upper left part of a surface be drawn on like a bitmap.
class t_surface_adaptor_16 : public t_abstract_bitmap<unsigned short>
{
public:
	t_surface_adaptor_16(t_abstract_bitmap<unsigned short>* surface, t_screen_point size);
	virtual ~t_surface_adaptor_16();
};

#endif
