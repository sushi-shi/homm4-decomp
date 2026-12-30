// Surfaces of Direct Draw with pixels of 16 bits.
#ifndef DIRECT_SURFACE_16_H
#define DIRECT_SURFACE_16_H

#include "abstract_bitmap.h"
#include "screen_point.h"
#include "uncopyable.h"

struct IDirectDraw7;
struct IDirectDrawSurface7;

class t_direct_surface_16 : private t_uncopyable
{
public:
	t_direct_surface_16(int width, int height, IDirectDraw7* direct_draw, int red_mask, int green_mask, int blue_mask);
	virtual ~t_direct_surface_16();

	IDirectDrawSurface7* get_surface()
	{
		return m_surface;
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
	int                  m_width;
	int                  m_height;
	IDirectDrawSurface7* m_surface; // NULL if Direct Draw made none
}; // SIZE(t_direct_surface_16, 0x10)

// Lets the upper left part of a surface be drawn on like a bitmap. The surface
// is locked for as long.
class t_surface_adaptor_16 : public t_abstract_bitmap<unsigned short>
{
public:
	t_surface_adaptor_16(IDirectDrawSurface7* surface, t_screen_point size);
	virtual ~t_surface_adaptor_16();

private:
	IDirectDrawSurface7* m_surface;
}; // SIZE(t_surface_adaptor_16, 0x18)

IDirectDraw7* get_direct_draw(IDirectDrawSurface7* surface);

#endif
