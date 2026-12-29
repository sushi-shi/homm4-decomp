// Device contexts of Windows that give themselves back.
#ifndef DEVICE_CONTEXT_H
#define DEVICE_CONTEXT_H

#include "uncopyable.h"

#include <windows.h>

class t_auto_dc : private t_uncopyable
{
public:
	virtual ~t_auto_dc()
	{
	}

	HDC get() const
	{
		return m_dc;
	}
	operator HDC() const
	{
		return m_dc;
	}

protected:
	t_auto_dc(HDC dc)
		: m_dc(dc)
	{
	}

private:
	HDC m_dc;
};

// The one of a window, or with NULL of the whole screen.
class t_client_dc : public t_auto_dc
{
public:
	t_client_dc(HWND window)
		: t_auto_dc(GetDC(window))
	{
		m_window = window;
	}
	virtual ~t_client_dc()
	{
		ReleaseDC(m_window, get());
	}

private:
	HWND m_window;
};

// One in memory for the bitmaps that suit another one.
class t_compatible_dc : public t_auto_dc
{
public:
	t_compatible_dc(HDC dc)
		: t_auto_dc(CreateCompatibleDC(dc))
	{
	}
	virtual ~t_compatible_dc()
	{
		DeleteDC(get());
	}
};

// Keeps an object, such as a bitmap or a font, selected as long as it exists.
//
// Evidence: the debug build has the destructor in front of the constructor, which is
// defined behind the class.
template <class t_object>
class t_gdi_selector
{
public:
	t_gdi_selector(HDC dc, t_object object);
	~t_gdi_selector()
	{
		SelectObject(m_dc, m_old_object);
	}

private:
	HDC      m_dc;
	t_object m_old_object;
};

template <class t_object>
inline t_gdi_selector<t_object>::t_gdi_selector(HDC dc, t_object object)
{
	m_dc = dc;
	m_old_object = static_cast<t_object>(SelectObject(dc, object));
}

#endif
