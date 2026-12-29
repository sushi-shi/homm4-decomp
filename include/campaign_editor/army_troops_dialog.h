// The part of a dialog that shows the seven places of an army for stacks. It works on a copy of
// the troops and writes them back when the page takes its data.
//
// Evidence: the names of the classes stand in the type information. The names of the members and
// of the clients' functions are ours.
#ifndef ARMY_TROOPS_DIALOG_H
#define ARMY_TROOPS_DIALOG_H

#include <memory>
#include <string>

#include "dialog_template_data.h"
#include "drag_listbox.h"
#include "editor_army_troops.h"

class t_army_troops_dialog;
class t_army_troops_listbox;
class t_edit_script_context_info;

// Hears of every change.
class t_army_troops_dialog_client
{
public:
	virtual void on_troops_changed(t_army_troops_dialog& dialog, t_editor_army_troops const& troops) = 0;

protected:
	~t_army_troops_dialog_client()
	{
	}
}; // SIZE(t_army_troops_dialog_client, 0x4)

class t_army_troops_listbox_client
{
public:
	virtual bool can_drag(t_army_troops_listbox& listbox, int index) = 0;
	virtual void on_dropped(t_army_troops_listbox& listbox, int source, int destination) = 0;

protected:
	~t_army_troops_listbox_client()
	{
	}
}; // SIZE(t_army_troops_listbox_client, 0x4)

class t_army_troops_listbox : public t_drag_listbox
{
public:
	t_army_troops_listbox(t_army_troops_listbox_client& client)
		: m_client(client)
	{
	}

	virtual BOOL BeginDrag(CPoint pt);
	virtual void Dropped(int nSrcIndex, CPoint pt);

private:
	t_army_troops_listbox_client& m_client;
}; // SIZE(t_army_troops_listbox, 0x44)

class t_army_troops_dialog : public CDialog, private t_army_troops_listbox_client
{
public:
	t_army_troops_dialog(t_army_troops_dialog_client* client, UINT id, CWnd* parent, t_editor_army_troops& troops,
	                     t_edit_script_context_info const& context, bool only_creatures);
	t_army_troops_dialog(UINT id, CWnd* parent, t_editor_army_troops& troops, t_edit_script_context_info const& context,
	                     bool only_creatures);
	virtual ~t_army_troops_dialog();

	virtual bool can_drag(t_army_troops_listbox& listbox, int index);
	virtual void on_dropped(t_army_troops_listbox& listbox, int source, int destination);

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	afx_msg void on_double_clicked();
	afx_msg void on_new_creature_stack();
	afx_msg void on_new_edit_clicked();
	afx_msg void on_new_hero();
	afx_msg void on_remove_clicked();
	afx_msg void on_remove_all_clicked();
	afx_msg void on_selection_changed();
	afx_msg void OnEnable(BOOL bEnable);
	afx_msg int  OnVKeyToItem(UINT nKey, CListBox* pListBox, UINT nIndex);
	DECLARE_MESSAGE_MAP()

private:
	void create_stack(int x, int y); // of the menu that asks which kind
	void edit_stack();
	void fill_list();
	void notify_client()
	{
		if (m_client != NULL)
			m_client->on_troops_changed(*this, m_stacks);
	}
	void set_selected_stack(std::auto_ptr<t_editor_army_stack> stack);
	void split_button_text();

	t_army_troops_dialog_client*     m_client; // can be NULL
	t_editor_army_troops&            m_troops;
	t_edit_script_context_info const& m_context;
	bool                             m_only_creatures;
	t_dialog_template                m_dialog_template;
	t_editor_army_troops             m_stacks;
	t_army_troops_listbox            m_listbox;
	CButton                          m_new_edit_button;
	CButton                          m_remove_button;
	CButton                          m_remove_all_button;
	std::string                      m_new_text; // the two lines of the button's text in the table
	std::string                      m_edit_text;
}; // SIZE(t_army_troops_dialog, 0x1a8)

#endif
