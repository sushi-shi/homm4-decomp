#ifndef OWNABLE_OWNER_PANE_H
#define OWNABLE_OWNER_PANE_H

#include "dialog_template_data.h"
#include "player_color.h"

class t_edit_adv_object_context;

// The part of a dialog that chooses the player who owns an object: a button for each.
//
// Evidence: the class's name stands in the type information. The names of the file and of the
// members are ours.
class t_ownable_owner_pane : public CDialog
{
public:
	t_ownable_owner_pane(CWnd* parent, t_player_color& owner, t_edit_adv_object_context const& context);

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();

private:
	t_player_color&                  m_owner; // follows the buttons with each UpdateData
	t_edit_adv_object_context const& m_context;
	t_dialog_template                m_dialog_template;
	CButton                          m_no_player_button;
	CButton                          m_red_button;
	CButton                          m_blue_button;
	CButton                          m_green_button;
	CButton                          m_orange_button;
	CButton                          m_purple_button;
	CButton                          m_teal_button;
};

#endif
