#ifndef DISABLED_CHECK_LISTBOX_H
#define DISABLED_CHECK_LISTBOX_H

// A list of check boxes with three states, drawn with the editor's own icons: an item is
// unchecked, checked, or disabled.
//
// Evidence: the class's name stands in the editor's type information. The names of the file and
// of the members are ours.
class t_disabled_check_listbox : public CCheckListBox
{
public:
	t_disabled_check_listbox();

	int  get_checked_count();
	int  get_disabled_count();
	BOOL is_checked(int index);
	bool is_disabled(int index);
	void set_checked(int index);
	void set_disabled(int index);
	void set_unchecked(int index);

	virtual void DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct);

protected:
	virtual BOOL OnChildNotify(UINT message, WPARAM wParam, LPARAM lParam, LRESULT* pResult);
};

#endif
