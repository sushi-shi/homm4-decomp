#include "stdafx.h"

#include "fixed_size_docking_frame.h"

#include "constructor_failure.h"

BEGIN_MESSAGE_MAP(t_fixed_size_docking_frame, t_fixed_size_control_bar)
	ON_WM_SIZE()
END_MESSAGE_MAP()

VA(0x005c22d0, 0x15c)
t_fixed_size_docking_frame::t_fixed_size_docking_frame(CWnd* parent, char const* window_name, UINT id,
                                                       CSize const& size)
{
	static CString const s_class_name
		= AfxRegisterWndClass(CS_DBLCLKS | CS_HREDRAW | CS_VREDRAW, LoadCursor(NULL, IDC_ARROW),
	                          reinterpret_cast<HBRUSH>(COLOR_3DFACE + 1));

	if (!create(s_class_name, window_name, id, WS_CHILD | WS_VISIBLE | CBRS_LEFT | CBRS_TOOLTIPS | CBRS_SIZE_DYNAMIC,
	            k_sec_bar_own_borders | k_sec_bar_gripper | k_sec_bar_close_button | k_sec_bar_expand_button,
	            size, parent))
		throw t_constructor_failure<t_fixed_size_docking_frame>();
}

VA(0x005c25c0, 0x88)
t_fixed_size_docking_frame::~t_fixed_size_docking_frame()
{
}

VA(0x005c2650, 0x13e)
void t_fixed_size_docking_frame::set_client(t_shared_ptr<CWnd> client)
{
	if (client.get() != NULL)
	{
		CRect rect;

		calc_client_rect(rect);
		client->MoveWindow(&rect);
	}
	m_client = client;
}

VA(0x005c2790, 0x61)
void t_fixed_size_docking_frame::OnSize(UINT nType, int cx, int cy)
{
	t_fixed_size_control_bar::OnSize(nType, cx, cy);
	if (m_client.get() != NULL)
	{
		CRect rect;

		calc_client_rect(rect);
		m_client->MoveWindow(&rect);
	}
}

VA(0x005c2800, 0xd)
BOOL t_fixed_size_docking_frame::PreTranslateMessage(MSG* message)
{
	return CWnd::PreTranslateMessage(message);
}
