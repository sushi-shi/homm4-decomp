// The page of the dialog for the tool bars on which the user changes the list of the brushes for
// obstacles.
//
// Evidence: the name of the class is in the type information. The names of the members are ours,
// those of the handlers follow the messages.
#ifndef OBSTACLE_BRUSH_CUSTOMIZE_PAGE_H
#define OBSTACLE_BRUSH_CUSTOMIZE_PAGE_H

#include "dialog_template_data.h"
#include "obstacle_paint_brush_list.h"

class t_obstacle_brush_customize_page : public CPropertyPage
{
public:
	t_obstacle_brush_customize_page();
	virtual ~t_obstacle_brush_customize_page();

	bool is_changed() const
	{
		return m_is_changed;
	}

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	virtual void OnOK();
	afx_msg void on_add_button_clicked();
	afx_msg void on_brush_selected();
	afx_msg void on_change_button_clicked();
	afx_msg void on_copy_button_clicked();
	afx_msg void on_delete_button_clicked();
	afx_msg void on_export_brush_clicked();
	afx_msg void on_export_brush_text_clicked();
	afx_msg void on_import_brush_clicked();
	afx_msg void on_import_brush_text_clicked();
	afx_msg void on_reset_button_clicked();
	DECLARE_MESSAGE_MAP()

private:
	void edit_brush(); // the chosen one
	void fill_brush_list();
	// Four buttons are for the chosen brush only.
	void update_buttons()
	{
		if (m_brush_list.GetCurSel() < 0)
		{
			m_delete_button.EnableWindow(FALSE);
			m_change_button.EnableWindow(FALSE);
			m_export_button.EnableWindow(FALSE);
			m_copy_button.EnableWindow(FALSE);
		}
		else
		{
			m_delete_button.EnableWindow(TRUE);
			m_change_button.EnableWindow(TRUE);
			m_export_button.EnableWindow(TRUE);
			m_copy_button.EnableWindow(TRUE);
		}
	}

	CListBox                    m_brush_list;
	CButton                     m_delete_button;
	CButton                     m_change_button;
	CButton                     m_export_button;
	CButton                     m_copy_button;
	t_dialog_template           m_template;
	t_obstacle_paint_brush_list m_brushes;
	bool                        m_is_changed;
}; // SIZE(t_obstacle_brush_customize_page, 0x1cc)

#endif
