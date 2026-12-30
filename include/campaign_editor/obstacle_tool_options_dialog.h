// The options of the tool that covers ground with obstacles: the brush, its size, whether the
// mouse adds to the area or takes away from it, and the button that fills the area.
//
// Evidence: the name of the class is in the type information. The names of the members and of the
// file are ours.
#ifndef OBSTACLE_TOOL_OPTIONS_DIALOG_H
#define OBSTACLE_TOOL_OPTIONS_DIALOG_H

#include "campaign_doc.h"
#include "dialog_template_data.h"

class t_obstacle_paint_brush;

class t_obstacle_tool_options_dialog : public CDialog, private t_campaign_doc_body_viewer
{
public:
	t_obstacle_tool_options_dialog(CWnd* parent); // throw( t_constructor_failure<t_obstacle_tool_options_dialog> )
	virtual ~t_obstacle_tool_options_dialog();

	void  clear_document();
	CSize get_size() const;
	void  refresh_brushes(); // after the user has changed the list of the brushes
	void  set_brush_size(int size);
	void  set_document(t_campaign_doc& document);

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	afx_msg void OnDestroy();
	afx_msg void on_brush_selected();
	afx_msg void on_brush_size_selected();
	afx_msg void on_erase_clicked();
	afx_msg void on_fill_clicked();
	afx_msg void on_info_clicked();
	afx_msg void on_paint_clicked();
	DECLARE_MESSAGE_MAP()

private:
	virtual void on_closing();
	virtual void on_obstacle_area_changed(int map_id);
	virtual void on_redo();
	virtual void on_undo();

	void                          fill_brush_box();
	t_obstacle_paint_brush const* get_selected_brush() const; // null for none
	void                          update_fill_button();

	CComboBox         m_brush_size_box;
	CButton           m_info_button;
	CButton           m_erase_button;
	CButton           m_paint_button;
	CComboBox         m_brush_box;
	CButton           m_fill_button;
	t_dialog_template m_dialog_template;
	t_campaign_doc*   m_document;
}; // SIZE(t_obstacle_tool_options_dialog, 0x1d0)

#endif
