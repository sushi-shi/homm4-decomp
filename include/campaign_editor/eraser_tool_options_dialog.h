// The options of the tool that removes objects and roads from the map: the size of the brush. It
// shares the resource with the tools of the terrain, and leaves their type of terrain disabled.
//
// Evidence: both classes are in the type information. The names of the members and of the file are
// ours.
#ifndef ERASER_TOOL_OPTIONS_DIALOG_H
#define ERASER_TOOL_OPTIONS_DIALOG_H

#include "dialog_template_data.h"

class t_eraser_tool_options_dialog;

class t_eraser_tool_options_dialog_client
{
public:
	virtual void on_brush_size_changed(t_eraser_tool_options_dialog& dialog, int size);

protected:
	~t_eraser_tool_options_dialog_client()
	{
	}
}; // SIZE(t_eraser_tool_options_dialog_client, 0x4)

class t_eraser_tool_options_dialog : public CDialog
{
public:
	t_eraser_tool_options_dialog(CWnd* parent, t_eraser_tool_options_dialog_client& client, int brush_size);

	CSize get_size() const;
	void  set_brush_size(int size);

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	// Enter and Escape leave the tool window open.
	virtual void OnOK()
	{
	}
	virtual void OnCancel()
	{
	}

	afx_msg void on_brush_size_clicked();
	afx_msg void OnDestroy();
	DECLARE_MESSAGE_MAP()

private:
	t_eraser_tool_options_dialog_client& m_client;
	int                                  m_brush_size; // the number of the button
	t_dialog_template                    m_template;
	bool                                 m_initialized;
	CStatic                              m_terrain_type_label;
	CComboBox                            m_terrain_type_box;
}; // SIZE(t_eraser_tool_options_dialog, 0xe4)

#endif
