#include "stdafx.h"

#include "focus_rect_static.h"

BEGIN_MESSAGE_MAP(t_focus_rect_static, CStatic)
	//{{AFX_MSG_MAP(t_focus_rect_static)
	ON_WM_PAINT()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

// Shows or hides the focus rectangle, and has the control painted again when that changes.
VA(0x005c2830, 0x1f)
void t_focus_rect_static::show_focus_rect(bool show)
{
	if (show != m_show_focus_rect)
	{
		m_show_focus_rect = show;
		Invalidate();
	}
}

// Lets the control paint itself and then draws the focus rectangle on top,
// inside what had to be painted.
VA(0x005c2860, 0xcb)
void t_focus_rect_static::OnPaint()
{
	if (m_show_focus_rect)
	{
		CRect update_rect;
		bool  has_update = GetUpdateRect(&update_rect) != 0;

		Default();
		if (has_update)
		{
			CClientDC dc(this);
			CRect     client_rect;

			dc.SelectClipRgn(NULL);
			dc.IntersectClipRect(&update_rect);
			GetClientRect(&client_rect);
			dc.DrawFocusRect(&client_rect);
		}
	}
	else
		Default();
}
