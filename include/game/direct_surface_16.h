// The surfaces that the windows are painted on: pictures of 16 bits in memory. On Windows they were surfaces of
// Direct Draw.
#ifndef DIRECT_SURFACE_16_H
#define DIRECT_SURFACE_16_H

#include "fixed_ints.h"
#include "abstract_bitmap.h"
#include "screen_point.h"
#include "uncopyable.h"

class t_direct_surface_16 : private t_uncopyable
{
public:
	t_direct_surface_16(i32 width, i32 height);
	virtual ~t_direct_surface_16();

	t_abstract_bitmap<u16>* get_surface()
	{
		return &m_surface;
	}
	i32 get_height() const
	{
		return m_height;
	}
	i32 get_width() const
	{
		return m_width;
	}

private:
	i32                             m_width;
	i32                             m_height;
	t_memory_bitmap<u16> m_surface;
};

// Lets the upper left part of a surface be drawn on like a bitmap.
class t_surface_adaptor_16 : public t_abstract_bitmap<u16>
{
public:
	t_surface_adaptor_16(t_abstract_bitmap<u16>* surface, t_screen_point size);
	virtual ~t_surface_adaptor_16();
};

#endif
