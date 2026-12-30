// The view of a campaign: the window of its map, or of its maps with a tab for each.
#ifndef CAMPAIGN_VIEW_H
#define CAMPAIGN_VIEW_H

#include "fixed_ints.h"
#include "adv_map_point.h"
#include "minimization_noticer.h"
#include "owned_ptr.h"
#include "screen_point.h"
#include "screen_rect.h"

class t_campaign_doc;
class t_campaign_view;
class t_map_window;

class t_campaign_view_client
{
public:
	virtual void on_mouse_at(t_campaign_view& view, t_map_point_2d const& point) = 0;
	virtual void on_mouse_left(t_campaign_view& view) = 0;
	virtual void on_view_moved(t_campaign_view& view, t_screen_point const& pos) = 0;
	virtual void on_activated(t_campaign_view& view, bool activated) = 0;
	virtual void on_destroyed(t_campaign_view& view) = 0;
	virtual void on_view_resized(t_campaign_view& view, t_screen_point const& pos, t_screen_point const& size) = 0;
	virtual void on_view_level_changed(t_campaign_view& view, i32 level) = 0;
	virtual void on_map_selected(t_campaign_view& view, i32 map_id) = 0;

protected:
	~t_campaign_view_client()
	{
	}
};

class t_campaign_view : public CView, public t_minimization_noticer
{
public:
	t_campaign_view(CWnd* parent, UINT id, CCreateContext* context, t_campaign_view_client& client,
                 i32 minimized_count); // throw( t_constructor_failure<t_campaign_view> )
	virtual ~t_campaign_view();

	t_campaign_doc* get_document() const;
	i32             get_map_id() const; // of the map that is shown, or k_no_map
	i32             get_view_level() const;
	t_screen_rect   get_view_rect() const;
	i32             get_selected_object_id() const; // k_no_object for none
	void            move_view(t_screen_point const& pos);
	virtual void    on_minimize();
	virtual void    on_restore();
	void            resize_view(t_screen_point const& pos, t_screen_point const& size);
	void            set_num_levels(i32 num_levels);
	void            set_view_level(i32 level);
	void            select_map(i32 map_id);
	void            select_object(i32 const& object_id);
	t_map_window*   get_map_window();

protected:
	virtual BOOL PreCreateWindow(CREATESTRUCT& cs);
	// t_child_frame owns this window. CView would delete it when the handle goes away.
	virtual void PostNcDestroy();

	afx_msg void OnSize(UINT nType, i32 cx, i32 cy);
	virtual BOOL OnCmdMsg(UINT nID, i32 nCode, void* pExtra, AFX_CMDHANDLERINFO* pHandlerInfo);
	virtual void OnInitialUpdate();
	virtual void OnActivateView(BOOL bActivate, CView* pActivateView, CView* pDeactiveView);
	virtual void OnDraw(CDC* pDC);
	afx_msg void OnSetFocus(CWnd* pOldWnd);
	afx_msg void OnDestroy();
	DECLARE_DYNAMIC(t_campaign_view)
	DECLARE_MESSAGE_MAP()

private:
	class t_impl;

	t_owned_ptr<t_impl> m_impl;
};

#endif
