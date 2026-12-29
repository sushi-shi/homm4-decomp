// Changes of a device context that end with a block.
//
// Evidence: the calls at the end of the functions, on the way of an exception as well. The two
// functions for colors are called through the stubs that VC6 makes for a pointer to a virtual
// member, which it does only where such a pointer is a constant, as in a template. All names are
// ours.
#ifndef MFC_DC_STATE_H
#define MFC_DC_STATE_H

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

template <int (CDC::*t_set_mode)(int)>
class t_dc_mode
{
public:
	t_dc_mode(CDC& dc, int mode);
	~t_dc_mode();

private:
	CDC& m_dc;
	int  m_old_mode;
}; // SIZE(t_dc_mode, 0x8)

template <int (CDC::*t_set_mode)(int)>
t_dc_mode<t_set_mode>::t_dc_mode(CDC& dc, int mode)
	: m_dc(dc), m_old_mode((dc.*t_set_mode)(mode))
{
}

template <int (CDC::*t_set_mode)(int)>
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
	t_dc_window_origin(CDC& dc, int x, int y)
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
}; // SIZE(t_dc_window_origin, 0xc)

#endif
