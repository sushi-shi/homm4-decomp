// The dialog for one obstacle brush: its name and description, and its layers, of which it shows
// one at a time with the obstacles in it. Beside them stand the palettes from which the user drags
// the obstacles.
//
// The dialog changes a copy of the brush. OK writes the copy back.
//
// Evidence: the names of the unit and the class are in the type information. The names of the
// members are ours; the message handlers are named after the texts of the controls.
#ifndef OBSTACLE_BRUSH_PROPERTIES_DIALOG_H
#define OBSTACLE_BRUSH_PROPERTIES_DIALOG_H

#include <afxcmn.h>

#include "dialog_template_data.h"
#include "obstacle_paint_brush.h"
#include "owned_ptr.h"

class t_adv_object_palette_metagroup_window;
class t_obstacle_brush_layer_window;

class t_obstacle_brush_properties_dialog : public CDialog
{
public:
	t_obstacle_brush_properties_dialog(CWnd* parent, t_obstacle_paint_brush& brush);
	                                   // throw(
	                                   // t_constructor_failure<t_obstacle_brush_properties_dialog>
	                                   // )
	virtual ~t_obstacle_brush_properties_dialog();

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	virtual void OnOK();

	afx_msg void on_layer_selected();
	afx_msg void on_extend_past_outer_clicked();
	afx_msg void on_delete_layer_clicked();
	afx_msg void on_add_layer_clicked();
	afx_msg void on_move_layer_clicked();

	DECLARE_MESSAGE_MAP()

private:
	void enable_controls();
	void fill_layer_list();
	bool save_layer(); // false if a number is out of its range; the user has seen a message then
	void show_layer();

	CString         m_description;
	CString         m_name;
	CButton         m_delete_button;
	CEdit           m_outer_extension_edit;
	CSpinButtonCtrl m_outer_extension_spin;
	CButton         m_extend_past_outer_button;
	CString         m_fill_factor;
	CSpinButtonCtrl m_fill_factor_spin;
	CComboBox       m_layer_list;
	CString         m_width;
	CSpinButtonCtrl m_width_spin;
	CEdit           m_width_edit;
	CButton         m_move_button;

	t_obstacle_paint_brush_layer*                      m_layer; // the one that is shown
	int                                                m_layer_index;
	t_dialog_template                                  m_dialog_template;
	t_obstacle_paint_brush&                            m_brush;
	t_obstacle_paint_brush                             m_copy;
	t_owned_ptr<t_adv_object_palette_metagroup_window> m_palettes_window;
	t_owned_ptr<t_obstacle_brush_layer_window>         m_layer_window;
}; // SIZE(t_obstacle_brush_properties_dialog, 0x2cc)

#endif
