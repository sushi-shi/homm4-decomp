#include "stdafx.h"

#include "docking_frame.h"

#include "constructor_failure.h"

BEGIN_MESSAGE_MAP(t_docking_frame, SECControlBar)
	ON_WM_SIZE()
END_MESSAGE_MAP()

t_docking_frame::t_docking_frame(CWnd* parent, char const* window_name, UINT id)
{
	static CString const s_class_name
		= AfxRegisterWndClass(CS_DBLCLKS | CS_HREDRAW | CS_VREDRAW, LoadCursor(NULL, IDC_ARROW),
	                          reinterpret_cast<HBRUSH>(COLOR_3DFACE + 1));

	if (!Create(s_class_name, window_name, id, WS_CHILD | WS_VISIBLE | CBRS_LEFT | CBRS_TOOLTIPS | CBRS_SIZE_DYNAMIC,
             CBRS_EX_COOL,
             CRect(0, 0, 0, 0), parent))
		throw t_constructor_failure<t_docking_frame>();
}

t_docking_frame::~t_docking_frame()
{
}

void t_docking_frame::set_client(t_shared_ptr<CWnd> client)
{
	if (client.get() != NULL)
	{
		CRect rect;

		GetInsideRect(rect);
		client->MoveWindow(&rect);
	}
	m_client = client;
}

void t_docking_frame::OnSize(UINT nType, i32 cx, i32 cy)
{
	SECControlBar::OnSize(nType, cx, cy);
	if (m_client.get() != NULL)
	{
		CRect rect;

		GetInsideRect(rect);
		m_client->MoveWindow(&rect);
	}
}

BOOL t_docking_frame::PreTranslateMessage(MSG* message)
{
	return CWnd::PreTranslateMessage(message);
}
