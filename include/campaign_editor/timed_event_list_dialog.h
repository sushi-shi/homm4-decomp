// The list of the timed events of a map, a town or an army, in the order of their days. The user
// drags the events of one day to put them in another order.
//
// Evidence: the names of the classes are in the type information, those of the other members and
// of the file are ours. The template over the base is t_timed_event_list_dialog.
#ifndef TIMED_EVENT_LIST_DIALOG_H
#define TIMED_EVENT_LIST_DIALOG_H

#include <string>

#include "drag_listbox.h"
#include "editor_timed_event.h"

class t_timed_event_listbox;

class t_timed_event_listbox_client
{
public:
	virtual bool can_drop(t_timed_event_listbox& listbox, int source, int destination) = 0;
	virtual void on_drop(t_timed_event_listbox& listbox, int source, int destination) = 0;
}; // SIZE(t_timed_event_listbox_client, 0x4)

class t_timed_event_listbox : public t_drag_listbox
{
public:
	t_timed_event_listbox(t_timed_event_listbox_client& client)
		: m_client(client)
	{
	}

	virtual BOOL BeginDrag(CPoint pt);
	virtual UINT Dragging(CPoint pt);
	virtual void Dropped(int nSrcIndex, CPoint pt);

private:
	t_timed_event_listbox_client& m_client;
}; // SIZE(t_timed_event_listbox, 0x44)

// The order of the list.
struct t_timed_event_less
{
	bool operator()(t_editor_timed_event const& left, t_editor_timed_event const& right) const;
};

// Receives the messages: a message map of MFC cannot belong to a template.
class t_timed_event_list_dialog_base : public CDialog
{
protected:
	virtual void on_event_double_clicked() = 0;
	virtual void on_edit_clicked() = 0;
	virtual void on_new_clicked() = 0;
	virtual void on_remove_clicked() = 0;
	virtual void on_remove_all_clicked() = 0;
	virtual void on_selection_changed() = 0;
	virtual int  OnVKeyToItem(UINT nKey, CListBox* pListBox, UINT nIndex) = 0;
	DECLARE_MESSAGE_MAP()
}; // SIZE(t_timed_event_list_dialog_base, 0x5c)

std::string get_description(t_editor_timed_event const& event); // the name and the first day

#endif
