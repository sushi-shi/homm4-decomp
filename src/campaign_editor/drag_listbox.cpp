#include "stdafx.h"

#include "drag_listbox.h"

void t_drag_listbox::DrawInsert(int nItem)
{
	if (nItem != m_nLast)
	{
		DrawSingle(m_nLast);
		DrawSingle(nItem);
		m_nLast = nItem;
	}
}

void t_drag_listbox::Dropped(int nSrcIndex, CPoint pt)
{
	DrawInsert(-1);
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
