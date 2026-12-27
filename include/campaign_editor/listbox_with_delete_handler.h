#ifndef LISTBOX_WITH_DELETE_HANDLER_H
#define LISTBOX_WITH_DELETE_HANDLER_H

#include "handler.h"

// A list box that tells its owner when the Delete key is released.
//
// Evidence: the class's name stands in the editor's type information. The names of the file and
// of the members are ours.
class t_listbox_with_delete_handler : public CListBox
{
public:
	void set_delete_handler(t_handler handler)
	{
		m_delete_handler = handler;
	}

protected:
	afx_msg void OnKeyUp(UINT nChar, UINT nRepCnt, UINT nFlags);
	DECLARE_MESSAGE_MAP()

private:
	t_handler m_delete_handler;
};

#endif
