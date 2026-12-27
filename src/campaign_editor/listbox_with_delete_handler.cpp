#include "stdafx.h"

#include "listbox_with_delete_handler.h"

BEGIN_MESSAGE_MAP(t_listbox_with_delete_handler, CListBox)
	ON_WM_KEYUP()
END_MESSAGE_MAP()

VA(0x005cb000, 0x27)
void t_listbox_with_delete_handler::OnKeyUp(UINT nChar, UINT nRepCnt, UINT nFlags)
{
	if (nChar == VK_DELETE)
		m_delete_handler();
	CListBox::OnKeyUp(nChar, nRepCnt, nFlags);
}
