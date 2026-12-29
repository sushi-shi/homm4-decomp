// The options of the tool that raises and lowers the ground: the size of the brush, and how far the
// ground around it follows.
//
// Evidence: both classes are in the type information. The names of the members and of the file are
// ours.
#ifndef ELEVATION_TOOL_OPTIONS_DIALOG_H
#define ELEVATION_TOOL_OPTIONS_DIALOG_H

#include "dialog_template_data.h"
#include "map_window.h"

class t_elevation_tool_options_dialog;

class t_elevation_tool_options_dialog_client
{
public:
	virtual void on_brush_size_changed(t_elevation_tool_options_dialog& dialog, int size);
	virtual void on_maximum_distance_changed(t_elevation_tool_options_dialog& dialog, int distance);

	virtual ~t_elevation_tool_options_dialog_client();
}; // SIZE(t_elevation_tool_options_dialog_client, 0x4)

class t_elevation_tool_options_dialog : public CDialog
{
public:
	t_elevation_tool_options_dialog(CWnd* parent, t_elevation_tool_options_dialog_client& client, int brush_size,
	                                int maximum_distance);

	CSize get_size() const;
	void  set_brush_size(int size);
	void  set_maximum_distance(int distance);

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
	t_dialog_template                       m_template;
	bool                                    m_initialized;
	t_elevation_tool_options_dialog_client& m_client;
	int                                     m_brush_size;
	int                                     m_maximum_distance;
}; // SIZE(t_elevation_tool_options_dialog, 0xe8)

#endif
