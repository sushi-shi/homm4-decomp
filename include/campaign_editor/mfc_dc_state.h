// Changes of a device context that end with a block.
#ifndef MFC_DC_STATE_H
#define MFC_DC_STATE_H

#include "fixed_ints.h"

template <class t_object>
class t_dc_selection
{
public:
	t_dc_selection(CDC& dc, t_object* object)
		: m_dc(dc), m_old_object(dc.SelectObject(object))
	{
	}
	~t_dc_selection()
	{
		m_dc.SelectObject(m_old_object);
	}

private:
	CDC&      m_dc;
	t_object* m_old_object;
};

template <COLORREF (CDC::*t_set_color)(COLORREF)>
class t_dc_color
{
public:
	t_dc_color(CDC& dc, COLORREF color);
	~t_dc_color();

private:
	CDC&     m_dc;
	COLORREF m_old_color;
};

template <COLORREF (CDC::*t_set_color)(COLORREF)>
t_dc_color<t_set_color>::t_dc_color(CDC& dc, COLORREF color)
	: m_dc(dc), m_old_color((dc.*t_set_color)(color))
{
}

template <COLORREF (CDC::*t_set_color)(COLORREF)>
t_dc_color<t_set_color>::~t_dc_color()
{
	(m_dc.*t_set_color)(m_old_color);
}

typedef t_dc_color<&CDC::SetBkColor>   t_dc_background_color;
typedef t_dc_color<&CDC::SetTextColor> t_dc_text_color;

template <i32 (CDC::*t_set_mode)(i32)>
class t_dc_mode
{
public:
	t_dc_mode(CDC& dc, i32 mode);
	~t_dc_mode();

private:
	CDC& m_dc;
	i32  m_old_mode;
};

template <i32 (CDC::*t_set_mode)(i32)>
t_dc_mode<t_set_mode>::t_dc_mode(CDC& dc, i32 mode)
	: m_dc(dc), m_old_mode((dc.*t_set_mode)(mode))
{
}

template <i32 (CDC::*t_set_mode)(i32)>
t_dc_mode<t_set_mode>::~t_dc_mode()
{
	(m_dc.*t_set_mode)(m_old_mode);
}

typedef t_dc_mode<&CDC::SetBkMode>         t_dc_background_mode; // whether the space around letters is painted
typedef t_dc_mode<&CDC::SetROP2>           t_dc_drawing_mode;
typedef t_dc_mode<&CDC::SetStretchBltMode> t_dc_stretch_mode;

class t_dc_window_origin
{
public:
	t_dc_window_origin(CDC& dc, i32 x, i32 y)
		: m_dc(dc), m_old_origin(dc.SetWindowOrg(x, y))
	{
	}
	~t_dc_window_origin()
	{
		m_dc.SetWindowOrg(m_old_origin);
	}

private:
	CDC&   m_dc;
	CPoint m_old_origin;
};

#endif
