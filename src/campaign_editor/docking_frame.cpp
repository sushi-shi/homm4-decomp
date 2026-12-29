#include "stdafx.h"

#include "docking_frame.h"

#include "constructor_failure.h"

BEGIN_MESSAGE_MAP(t_docking_frame, SECControlBar)
	ON_WM_SIZE()
END_MESSAGE_MAP()

VA(0x004dcc30, 0x16d)
t_docking_frame::t_docking_frame(CWnd* parent, char const* window_name, UINT id)
{
	static CString const s_class_name
		= AfxRegisterWndClass(CS_DBLCLKS | CS_HREDRAW | CS_VREDRAW, LoadCursor(NULL, IDC_ARROW),
	                          reinterpret_cast<HBRUSH>(COLOR_3DFACE + 1));

	if (!Create(s_class_name, window_name, id, WS_CHILD | WS_VISIBLE | CBRS_LEFT | CBRS_TOOLTIPS | CBRS_SIZE_DYNAMIC,
	            k_sec_bar_own_borders | k_sec_bar_gripper | k_sec_bar_close_button | k_sec_bar_expand_button,
	            CRect(0, 0, 0, 0), parent, NULL))
		throw t_constructor_failure<t_docking_frame>();
}

VA(0x004dcf60, 0x88)
t_docking_frame::~t_docking_frame()
{
}

VA(0x004dcff0, 0x13e)
void t_docking_frame::set_client(t_shared_ptr<CWnd> client)
{
	if (client.get() != NULL)
	{
		CRect rect;

		calc_client_rect(rect);
		client->MoveWindow(&rect);
	}
	m_client = client;
}

VA(0x004dd130, 0x61)
void t_docking_frame::OnSize(UINT nType, int cx, int cy)
{
	SECControlBar::OnSize(nType, cx, cy);
	if (m_client.get() != NULL)
	{
		CRect rect;

		calc_client_rect(rect);
		m_client->MoveWindow(&rect);
	}
}

// Evidence: folded with the equal function of t_fixed_size_docking_frame at 0x5c2800.
BOOL t_docking_frame::PreTranslateMessage(MSG* message)
{
	return CWnd::PreTranslateMessage(message);
}
