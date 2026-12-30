#include "stdafx.h"

#include "fixed_size_docking_frame.h"

#include "constructor_failure.h"

BEGIN_MESSAGE_MAP(t_fixed_size_docking_frame, t_fixed_size_control_bar)
	ON_WM_SIZE()
END_MESSAGE_MAP()

t_fixed_size_docking_frame::t_fixed_size_docking_frame(CWnd* parent, char const* window_name, UINT id,
                                                       CSize const& size)
{
	static CString const s_class_name
		= AfxRegisterWndClass(CS_DBLCLKS | CS_HREDRAW | CS_VREDRAW, LoadCursor(NULL, IDC_ARROW),
	                          reinterpret_cast<HBRUSH>(COLOR_3DFACE + 1));

	if (!create(s_class_name, window_name, id, WS_CHILD | WS_VISIBLE | CBRS_LEFT | CBRS_TOOLTIPS | CBRS_SIZE_DYNAMIC,
             CBRS_EX_COOL, size, parent))
		throw t_constructor_failure<t_fixed_size_docking_frame>();
}

t_fixed_size_docking_frame::~t_fixed_size_docking_frame()
{
}

void t_fixed_size_docking_frame::set_client(t_shared_ptr<CWnd> client)
{
	if (client.get() != NULL)
	{
		CRect rect;

		GetInsideRect(rect);
		client->MoveWindow(&rect);
	}
	m_client = client;
}

void t_fixed_size_docking_frame::OnSize(UINT nType, i32 cx, i32 cy)
{
	t_fixed_size_control_bar::OnSize(nType, cx, cy);
	if (m_client.get() != NULL)
	{
		CRect rect;

		GetInsideRect(rect);
		m_client->MoveWindow(&rect);
	}
}

BOOL t_fixed_size_docking_frame::PreTranslateMessage(MSG* message)
{
	return CWnd::PreTranslateMessage(message);
}
