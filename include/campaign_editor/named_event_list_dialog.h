// The list of the events that the maker of a map adds and names.
//
// Evidence: the base and the template over it are in the type information. The names of the members
// and of the file are ours.
#ifndef NAMED_EVENT_LIST_DIALOG_H
#define NAMED_EVENT_LIST_DIALOG_H

// Receives the messages: a message map of MFC cannot belong to a template.
class t_named_event_list_dialog_base : public CDialog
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
}; // SIZE(t_named_event_list_dialog_base, 0x5c)

#endif
