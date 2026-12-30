#ifndef DISABLED_CHECK_LISTBOX_H
#define DISABLED_CHECK_LISTBOX_H

#include "fixed_ints.h"

// A list of check boxes with three states, drawn with the editor's own icons: an item is
// unchecked, checked, or disabled.
class t_disabled_check_listbox : public CCheckListBox
{
public:
	t_disabled_check_listbox();

	i32  get_checked_count();
	i32  get_disabled_count();
	bool is_checked(i32 index);
	bool is_disabled(i32 index);
	void set_checked(i32 index);
	void set_disabled(i32 index);
	void set_unchecked(i32 index);

	virtual void DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct);

protected:
	virtual BOOL OnChildNotify(UINT message, WPARAM wParam, LPARAM lParam, LRESULT* pResult);
};

#endif
