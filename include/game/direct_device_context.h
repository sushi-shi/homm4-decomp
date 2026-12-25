// The device context of a surface of Direct Draw. The surface is locked as long as it exists.
#ifndef DIRECT_DEVICE_CONTEXT_H
#define DIRECT_DEVICE_CONTEXT_H

#include "uncopyable.h"

#include <windows.h>
#include <ddraw.h>

class t_direct_device_context : private t_uncopyable
{
public:
	t_direct_device_context(IDirectDrawSurface7* surface)
	{
		m_surface = surface;
		surface->GetDC(&m_dc);
	}
	~t_direct_device_context()
	{
		m_surface->ReleaseDC(m_dc);
	}

	operator HDC() const
	{
		return m_dc;
	}

private:
	IDirectDrawSurface7* m_surface;
	HDC                  m_dc;
};

#endif
