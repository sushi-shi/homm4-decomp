#include "stdafx.h"

#include "drag_listbox.h"

VA(0x004dd1c0, 0x25)
void t_drag_listbox::DrawInsert(int nItem)
{
	if (nItem != m_nLast)
	{
		DrawSingle(m_nLast);
		DrawSingle(nItem);
		m_nLast = nItem;
	}
}

VA(0x004dd1f0, 0xf9)
void t_drag_listbox::Dropped(int nSrcIndex, CPoint pt)
{
	DrawInsert(LB_ERR);
	if (nSrcIndex == LB_ERR)
		return;

	int index = ItemFromPt(pt);

	if (index == LB_ERR || index == nSrcIndex)
		return;

	CString text;
	DWORD   data;

	GetText(nSrcIndex, text);
	data = GetItemData(nSrcIndex);
	DeleteString(nSrcIndex);
	index = InsertString(index, text);
	SetItemData(index, data);
	SetCurSel(index);
}

// Marks where the dragged item would go, with a bar on the border of the item under the mouse, four
// pixels high. While C is dragged:
//
//     the mouse on B       on D
//         A                 A
//       =====               B
//         B                 C
//         C                 D
//         D               =====
//
// Drawing it a second time takes it away again.
VA(0x004dd2f0, 0x15b)
void t_drag_listbox::DrawSingle(int nIndex)
{
	if (nIndex == LB_ERR)
		return;

	int selection = GetCurSel();

	if (nIndex == selection)
		return;

	CBrush* brush = CDC::GetHalftoneBrush();
	CRect   rect;

	GetClientRect(&rect);

	CRgn region;

	region.CreateRectRgnIndirect(&rect);

	CClientDC dc(this);

	dc.SelectClipRgn(&region); // nothing outside of the list box
	GetItemRect(nIndex, &rect);
	if (nIndex > selection)
	{
		rect.top = rect.bottom - 2;
		rect.bottom += 2;
	}
	else
	{
		rect.bottom = rect.top + 2;
		rect.top -= 2;
	}

	CBrush* old_brush = dc.SelectObject(brush);

	dc.PatBlt(rect.left, rect.top, rect.Width(), rect.Height(), PATINVERT);
	dc.SelectObject(old_brush);
}
