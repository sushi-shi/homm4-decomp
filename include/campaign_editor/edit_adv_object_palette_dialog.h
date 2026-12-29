// The dialog that shows one palette of objects beside a list of all models. The user drags models
// into the palette.
//
// Evidence: the names of the unit and the class are in the type information. The names of the
// members are ours.
#ifndef EDIT_ADV_OBJECT_PALETTE_DIALOG_H
#define EDIT_ADV_OBJECT_PALETTE_DIALOG_H

#include <afxcmn.h>

#include "dialog_template_data.h"
#include "owned_ptr.h"

class t_adv_object_palette;
class t_adv_object_palette_window;

class t_edit_adv_object_palette_dialog : public CDialog
{
public:
	t_edit_adv_object_palette_dialog(CWnd* parent, t_adv_object_palette& palette);
	virtual ~t_edit_adv_object_palette_dialog();

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();

	afx_msg void on_begin_drag(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void on_close_button_clicked();
	afx_msg void OnDestroy();
	afx_msg void on_model_double_clicked(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnSize(UINT nType, int cx, int cy);

	DECLARE_MESSAGE_MAP()

private:
	CButton                                  m_close_button;
	CListCtrl                                m_model_list;
	t_adv_object_palette&                    m_palette;
	t_dialog_template                        m_dialog_template;
	bool                                     m_is_initialized;
	t_owned_ptr<t_adv_object_palette_window> m_window;
	CSize                                    m_size; // window size at initialization, then client size after OnSize
}; // SIZE(t_edit_adv_object_palette_dialog, 0xec)

#endif
