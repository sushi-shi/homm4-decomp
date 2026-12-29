#ifndef LINKED_OBJECT_LINK_PANE_H
#define LINKED_OBJECT_LINK_PANE_H

#include "dialog_template_data.h"

class t_edit_adv_object_context;
class t_editor_linked_object;

// The part of a dialog that ties a random object to a player, to a town with a name, or to nothing.
//
// Evidence: the class's name stands in the type information. The names of the file and of the
// members are ours.
class t_linked_object_link_pane : public CDialog
{
public:
	t_linked_object_link_pane(CWnd* parent, t_editor_linked_object& object, t_edit_adv_object_context const& context);

	// Gives the object what the controls show. True if that changes it.
	bool apply();

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	afx_msg void OnSetFocus(CWnd* pOldWnd);
	afx_msg void on_link_none_clicked();
	afx_msg void on_link_player_clicked();
	afx_msg void on_link_town_clicked();
	DECLARE_MESSAGE_MAP()

private:
	t_edit_adv_object_context const& m_context;
	t_dialog_template                m_dialog_template;
	CButton                          m_none_button;
	CComboBox                        m_town_box;
	CButton                          m_town_button;
	CComboBox                        m_player_box;
	CButton                          m_player_button;
	t_editor_linked_object&          m_object;
};

#endif
