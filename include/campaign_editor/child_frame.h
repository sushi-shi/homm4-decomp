// The window inside the main frame that shows a campaign.
#ifndef CHILD_FRAME_H
#define CHILD_FRAME_H

#include "fixed_ints.h"
#include "minimization_noticer.h"
#include "owned_ptr.h"

class t_campaign_view;
class t_campaign_view_client;

class t_child_frame : public SECWorksheet, public t_minimization_noticer
{
public:
	t_child_frame(CWnd* parent, UINT id, CCreateContext* context, t_campaign_view_client& client,
               bool parent_is_minimized); // throw( t_constructor_failure<t_child_frame> )
	virtual ~t_child_frame();

	virtual void on_minimize();
	virtual void on_restore();

	virtual BOOL OnCmdMsg(UINT nID, i32 nCode, void* pExtra, AFX_CMDHANDLERINFO* pHandlerInfo);

protected:
	virtual BOOL OnCreateClient(LPCREATESTRUCT lpcs, CCreateContext* pContext);
	virtual BOOL PreCreateWindow(CREATESTRUCT& cs);
	afx_msg void OnSize(UINT nType, i32 cx, i32 cy);
	DECLARE_DYNAMIC(t_child_frame)
	DECLARE_MESSAGE_MAP()

private:
	t_campaign_view_client*      m_client;
	bool                         m_is_minimized;
	bool                         m_parent_is_minimized;
	t_owned_ptr<t_campaign_view> m_view;
};

#endif
