// Surfaces of Direct Draw with pixels of 16 bits.
#ifndef DIRECT_SURFACE_16_H
#define DIRECT_SURFACE_16_H

#include "fixed_ints.h"
#include "abstract_bitmap.h"
#include "screen_point.h"
#include "uncopyable.h"

struct IDirectDraw7;
struct IDirectDrawSurface7;

class t_direct_surface_16 : private t_uncopyable
{
public:
	t_direct_surface_16(i32 width, i32 height, IDirectDraw7* direct_draw, i32 red_mask, i32 green_mask, i32 blue_mask);
	virtual ~t_direct_surface_16();

	IDirectDrawSurface7* get_surface()
	{
		return m_surface;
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
	i32                  m_width;
	i32                  m_height;
	IDirectDrawSurface7* m_surface; // NULL if Direct Draw made none
};

// Lets the upper left part of a surface be drawn on like a bitmap. The surface
// is locked for as long.
class t_surface_adaptor_16 : public t_abstract_bitmap<u16>
{
public:
	t_surface_adaptor_16(IDirectDrawSurface7* surface, t_screen_point size);
	virtual ~t_surface_adaptor_16();

private:
	IDirectDrawSurface7* m_surface;
};

IDirectDraw7* get_direct_draw(IDirectDrawSurface7* surface);

#endif
