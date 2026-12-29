#include "stdafx.h"

#include "child_frame.h"

#include "abstract_tile.h"
#include "campaign_view.h"
#include "constructor_failure.h"
#include "resource.h"
#include "tile_size.h"

IMPLEMENT_DYNAMIC(t_child_frame, SECWorksheet)

BEGIN_MESSAGE_MAP(t_child_frame, SECWorksheet)
	ON_WM_SIZE()
END_MESSAGE_MAP()

VA(0x004928e0, 0x135)
t_child_frame::t_child_frame(CWnd* parent, UINT id, CCreateContext* context, t_campaign_view_client& client,
                             bool parent_is_minimized)
	: m_client(&client), m_is_minimized(false), m_parent_is_minimized(parent_is_minimized)
{
	if (!LoadFrame(id, WS_OVERLAPPEDWINDOW | FWS_ADDTOTITLE, NULL, context))
		throw t_constructor_failure<t_child_frame>();
}

VA(0x00492ba0, 0x77)
t_child_frame::~t_child_frame()
{
}

VA(0x00492c20, 0x9)
void t_child_frame::on_minimize()
{
	m_parent_is_minimized = true;
	t_minimization_noticer::on_minimize();
}

VA(0x00492c30, 0xe)
void t_child_frame::on_restore()
{
	t_minimization_noticer::on_restore();
	m_parent_is_minimized = false;
}

VA(0x00492c40, 0x83)
BOOL t_child_frame::OnCmdMsg(UINT nID, int nCode, void* pExtra, AFX_CMDHANDLERINFO* pHandlerInfo)
{
	// The window with the focus comes first, so that these work in the fields of the bars too.
	if ((nID == ID_EDIT_CUT || nID == ID_EDIT_COPY || nID == ID_EDIT_PASTE || nID == ID_PASTE_OBJECT)
	    && (nCode == CN_UPDATE_COMMAND_UI || nCode == CN_COMMAND))
	{
		CWnd* focus = GetFocus();

		if (focus != NULL && focus->OnCmdMsg(nID, nCode, pExtra, pHandlerInfo))
			return TRUE;
	}
	return SECWorksheet::OnCmdMsg(nID, nCode, pExtra, pHandlerInfo);
}

VA(0x00492cd0, 0x99)
BOOL t_child_frame::OnCreateClient(LPCREATESTRUCT lpcs, CCreateContext* pContext)
{
	m_view.reset(new t_campaign_view(this, AFX_IDW_PANE_FIRST, pContext, *m_client,
	                                 m_is_minimized + m_parent_is_minimized));
	return TRUE;
}

VA(0x00492d70, 0x1c)
BOOL t_child_frame::PreCreateWindow(CREATESTRUCT& cs)
{
	BOOL result = SECWorksheet::PreCreateWindow(cs);

	if (result)
		cs.dwExStyle &= ~WS_EX_CLIENTEDGE;
	return result;
}

VA(0x00492d90, 0x53)
void t_child_frame::OnSize(UINT nType, int cx, int cy)
{
	SECWorksheet::OnSize(nType, cx, cy);
	if (nType == SIZE_MINIMIZED)
	{
		if (!m_is_minimized)
		{
			m_is_minimized = true;
			notify_of_minimization(*this);
		}
	}
	else if (m_is_minimized)
	{
		m_is_minimized = false;
		notify_of_restoration(*this);
	}
}
