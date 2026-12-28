#include "stdafx.h"

#include "dock_bar.h"

#include "fixed_size_control_bar.h"

IMPLEMENT_DYNCREATE(t_dock_bar, SECDockBar)

BEGIN_MESSAGE_MAP(t_dock_bar, SECDockBar)
END_MESSAGE_MAP()

VA(0x004dc4e0, 0x1b)
CSize t_floating_dock_bar::CalcFixedLayout(BOOL stretch, BOOL horizontal)
{
	return t_dock_bar::CalcFixedLayout(stretch, horizontal);
}

IMPLEMENT_DYNCREATE(t_mini_dock_frame_window, SECMiniDockFrameWnd)

BEGIN_MESSAGE_MAP(t_mini_dock_frame_window, SECMiniDockFrameWnd)
	ON_WM_CLOSE()
	ON_WM_NCLBUTTONDOWN()
	ON_WM_NCLBUTTONDBLCLK()
END_MESSAGE_MAP()

VA(0x004dc770, 0x1a8)
BOOL t_mini_dock_frame_window::Create(CWnd* parent, DWORD bar_style)
{
	// Laying out waits until something is docked: the frame would flash now.
	m_bInRecalcLayout = TRUE;

	DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU | MFS_MOVEFRAME | MFS_4THICKFRAME | MFS_SYNCACTIVE
	              | MFS_BLOCKSYSMENU | FWS_SNAPTOBARS;

	if (bar_style & CBRS_SIZE_DYNAMIC)
		style &= ~MFS_MOVEFRAME;

	if (!CMiniFrameWnd::CreateEx(0, NULL, &afxChNil, style, rectDefault, parent))
	{
		m_bInRecalcLayout = FALSE;
		return FALSE;
	}

	style = bar_style & (CBRS_ALIGN_LEFT | CBRS_ALIGN_RIGHT) ? CBRS_ALIGN_LEFT : CBRS_ALIGN_TOP;
	style |= bar_style & CBRS_FLOAT_MULTI;

	CMenu* system_menu = GetSystemMenu(FALSE);

	system_menu->DeleteMenu(SC_SIZE, MF_BYCOMMAND);
	system_menu->DeleteMenu(SC_MINIMIZE, MF_BYCOMMAND);
	system_menu->DeleteMenu(SC_MAXIMIZE, MF_BYCOMMAND);
	system_menu->DeleteMenu(SC_RESTORE, MF_BYCOMMAND);

	CString hide_text;

	if (hide_text.LoadString(AFX_IDS_HIDE))
	{
		system_menu->DeleteMenu(SC_CLOSE, MF_BYCOMMAND);
		system_menu->AppendMenu(MF_STRING | MF_ENABLED, SC_CLOSE, hide_text);
	}

	// The dock bar is made as a child of the parent and moves into this frame afterwards.
	if (!m_dock_bar->Create(parent, WS_CHILD | WS_VISIBLE | style, AFX_IDW_DOCKBAR_FLOAT))
	{
		m_bInRecalcLayout = FALSE;
		return FALSE;
	}

	m_dock_bar->SetParent(this);
	m_bInRecalcLayout = FALSE;
	return TRUE;
}

VA(0x004dc920, 0x4d)
void t_mini_dock_frame_window::RecalcLayout(BOOL notify)
{
	if (!m_bInRecalcLayout)
	{
		CMiniFrameWnd::RecalcLayout(notify);

		char title[_MAX_PATH];

		m_dock_bar->GetWindowText(title, sizeof(title));
		AfxSetWindowText(m_hWnd, title);
	}
}

VA(0x004dc970, 0x131)
void t_mini_dock_frame_window::move_and_recalc_layout(int x, int y, BOOL notify)
{
	if (!m_bInRecalcLayout)
	{
		m_bInRecalcLayout = TRUE;
		m_nIdleFlags &= ~(idleLayout | idleNotify);

		if (GetStyle() & FWS_SNAPTOBARS)
		{
			CRect rect(0, 0, 32767, 32767);

			RepositionBars(0, 0xffff, AFX_IDW_PANE_FIRST, reposQuery, &rect, &rect, FALSE);
			RepositionBars(0, 0xffff, AFX_IDW_PANE_FIRST, reposExtra, &m_rectBorder, &rect, TRUE);
			CalcWindowRect(&rect);
			SetWindowPos(NULL, x, y, rect.Width(), rect.Height(), SWP_NOACTIVATE | SWP_NOZORDER);
		}
		else
			RepositionBars(0, 0xffff, AFX_IDW_PANE_FIRST, reposExtra, &m_rectBorder);

		char title[_MAX_PATH];

		m_dock_bar->GetWindowText(title, sizeof(title));
		AfxSetWindowText(m_hWnd, title);
		m_bInRecalcLayout = FALSE;
	}
}

VA(0x004dcab0, 0xe)
void t_mini_dock_frame_window::OnClose()
{
	m_dock_bar->ShowAll(FALSE);
}

VA(0x004dcac0, 0xda)
void t_mini_dock_frame_window::OnNcLButtonDown(UINT hit_test, CPoint point)
{
	SetWindowPos(&wndTop, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE | SWP_NOACTIVATE);

	if (hit_test == HTCAPTION)
	{
		ActivateTopParent();

		if ((m_dock_bar->m_dwStyle & CBRS_FLOAT_MULTI) == 0)
		{
			int index = 1;
			CControlBar* bar = NULL;

			while (bar == NULL && index < m_dock_bar->m_arrBars.GetSize())
				bar = m_dock_bar->GetDockedControlBar(index++);
			bar->m_pDockContext->StartDrag(point);
			return;
		}
	}
	else if (hit_test >= HTSIZEFIRST && hit_test <= HTSIZELAST)
	{
		ActivateTopParent();

		int index = 1;
		CControlBar* bar = NULL;

		while (bar == NULL && index < m_dock_bar->m_arrBars.GetSize())
			bar = m_dock_bar->GetDockedControlBar(index++);
		bar->m_pDockContext->StartResize(hit_test, point);
		return;
	}
	CMiniFrameWnd::OnNcLButtonDown(hit_test, point);
}

VA(0x004dcba0, 0x5a)
void t_mini_dock_frame_window::OnNcLButtonDblClk(UINT hit_test, CPoint point)
{
	if (hit_test == HTCAPTION)
	{
		ActivateTopParent();

		if ((m_dock_bar->m_dwStyle & CBRS_FLOAT_MULTI) == 0)
		{
			int index = 1;
			CControlBar* bar = NULL;

			while (bar == NULL && index < m_dock_bar->m_arrBars.GetSize())
				bar = m_dock_bar->GetDockedControlBar(index++);
			bar->m_pDockContext->ToggleDocking();
			return;
		}
	}
	Default();
}
