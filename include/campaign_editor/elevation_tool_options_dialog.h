// The options of the tool that raises and lowers the ground: the size of the brush, and how far the
// ground around it follows.
#ifndef ELEVATION_TOOL_OPTIONS_DIALOG_H
#define ELEVATION_TOOL_OPTIONS_DIALOG_H

#include "fixed_ints.h"
#include "dialog_template_data.h"
#include "map_window.h"

class t_elevation_tool_options_dialog;

class t_elevation_tool_options_dialog_client
{
public:
	virtual void on_brush_size_changed(t_elevation_tool_options_dialog& dialog, i32 size);
	virtual void on_max_distance_changed(t_elevation_tool_options_dialog& dialog, i32 distance);

	virtual ~t_elevation_tool_options_dialog_client();
};

class t_elevation_tool_options_dialog : public CDialog
{
public:
	t_elevation_tool_options_dialog(CWnd* parent, t_elevation_tool_options_dialog_client& client, i32 brush_size,
                                 i32 max_distance);

	CSize get_size() const;
	void  set_brush_size(i32 size);
	void  set_max_distance(i32 distance);

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	// Enter and Escape leave the tool window open.
	virtual void OnOK();
	virtual void OnCancel();

	afx_msg void OnDestroy();
	afx_msg void OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
	DECLARE_MESSAGE_MAP()

private:
	CSliderCtrl                             m_distance_slider;
	CSliderCtrl                             m_brush_size_slider;
	t_dialog_template                       m_dialog_template;
	bool                                    m_initialized;
	t_elevation_tool_options_dialog_client& m_client;
	i32                                     m_brush_size;
	i32                                     m_max_distance;
};

#endif
