// The borders of the main frame to which control bars dock, and the small frames of the floating
// ones. They stand in for those of the toolkit, because a control bar with a fixed size is laid
// out differently here.
//
// Evidence: the names of the classes are in the type information, all other names are ours.
#ifndef DOCK_BAR_H
#define DOCK_BAR_H

#include "objective_toolkit.h"
#include "owned_ptr.h"

class t_dock_bar : public SECDockBar
{
	DECLARE_DYNCREATE(t_dock_bar)
	friend class t_mini_dock_frame_window;

public:
	t_dock_bar(BOOL is_floating = FALSE, BOOL unknown = FALSE)
		: SECDockBar(is_floating, unknown)
	{
	}

	virtual CSize CalcFixedLayout(BOOL stretch, BOOL horizontal);

protected:
	DECLARE_MESSAGE_MAP()
}; // SIZE(t_dock_bar, 0x118)

class t_floating_dock_bar : public t_dock_bar
{
public:
	t_floating_dock_bar()
		: t_dock_bar(TRUE)
	{
	}

	virtual CSize CalcFixedLayout(BOOL stretch, BOOL horizontal);
}; // SIZE(t_floating_dock_bar, 0x118)

// Its own dock bar takes the place of the one in the base class.
class t_mini_dock_frame_window : public SECMiniDockFrameWnd
{
	DECLARE_DYNCREATE(t_mini_dock_frame_window)

public:
	t_mini_dock_frame_window()
		: m_dock_bar(new t_floating_dock_bar)
	{
		m_dock_bar->m_bAutoDelete = FALSE;
	}

	virtual BOOL Create(CWnd* parent, DWORD bar_style);
	virtual void RecalcLayout(BOOL notify = TRUE);
	virtual void move_and_recalc_layout(int x, int y, BOOL notify);

protected:
	afx_msg void OnClose();
	afx_msg void OnNcLButtonDown(UINT hit_test, CPoint point);
	afx_msg void OnNcLButtonDblClk(UINT hit_test, CPoint point);
	DECLARE_MESSAGE_MAP()

private:
	t_owned_ptr<t_dock_bar> m_dock_bar;
}; // SIZE(t_mini_dock_frame_window, 0x28c)

#endif
