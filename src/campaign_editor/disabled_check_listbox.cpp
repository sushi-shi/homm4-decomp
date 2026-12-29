#include "stdafx.h"

#include "disabled_check_listbox.h"

#include <afxres.h>

#include "minimum_maximum.h"
#include "resource.h"

namespace
{
	int const k_windows_95_major_version = 4;

	// BS_AUTO3STATE cycles through these three values. The third marks an item as disabled.
	enum t_check_state
	{
		k_unchecked = BST_UNCHECKED,
		k_checked = BST_CHECKED,
		k_disabled = BST_INDETERMINATE
	};

	int const k_check_state_count = k_disabled + 1;

	// The size of one check box, as MFC's _AFX_CHECKLIST_STATE has it.
	struct t_check_size : public CSize
	{
		~t_check_size()
		{
		}
	};

	// The size of one of the three check boxes of MFC's bitmap.
	//
	// Retail bug: nothing sets `loaded`, so the bitmap is loaded for every item that is drawn.
	//
	// Evidence: the function that destroys `size` at the program's end is the first of the object,
	// in front of the constructor, and no body stands there: an ordinary function that DrawItem
	// took in twice and that the linker dropped. Its name, the type of `size` and the names of
	// both variables are ours.
	CSize const& get_check_size()
	{
		static t_check_size size;
		static bool         loaded;

		if (!loaded)
		{
			CBitmap bitmap;

			if (LOBYTE(GetVersion()) >= k_windows_95_major_version)
				bitmap.LoadBitmap(AFX_IDB_CHECKLISTBOX_95);
			else
				bitmap.LoadBitmap(AFX_IDB_CHECKLISTBOX_NT);

			BITMAP bm;

			bitmap.GetObject(sizeof(BITMAP), &bm);
			size.cx = bm.bmWidth / k_check_state_count;
			size.cy = bm.bmHeight;
		}
		return size;
	}

	// Draws a check box at the left of an item, in the middle of its height.
	//
	// Evidence: LINK met DrawIconEx behind the names of get_check_size and in front of those
	// of get_check_icon, so an ordinary function between the two calls it, and LINK dropped
	// it. Its name and parameters are ours. With the coordinates as parameters DrawItem
	// computes them too early.
	void draw_check_icon(CDC* dc, CRect const& rect, int height, HICON icon, CSize const& size)
	{
		DrawIconEx(dc->GetSafeHdc(), rect.left + 1, rect.top + maximum(0, (height - size.cy) / 2),
			icon, size.cx, size.cy, 0, NULL, DI_NORMAL);
	}

	// The small icon for a state of a check box, loaded when it is first asked for.
	//
	// Evidence: DrawItem has the body; that it was a function of its own is chosen, not proven.
	HICON get_check_icon(int check)
	{
		static HICON icons[k_check_state_count];

		if (icons[check] == NULL)
		{
			int  width = GetSystemMetrics(SM_CXSMICON);
			int  height = GetSystemMetrics(SM_CYSMICON);
			UINT id;

			switch (static_cast<t_check_state>(check))
			{
			case k_unchecked:
				id = IDI_CHECK_LISTBOX_UNCHECKED;
				break;
			case k_checked:
				id = IDI_CHECK_LISTBOX_CHECKED;
				break;
			case k_disabled:
				id = IDI_CHECK_LISTBOX_DISABLED;
				break;
			}

			HICON icon = static_cast<HICON>(LoadImage(AfxGetResourceHandle(), MAKEINTRESOURCE(id),
			                                           IMAGE_ICON, width, height, 0));

			icons[check] = icon;
		}
		return icons[check];
	}
}

VA(0x004da000, 0x4f)
t_disabled_check_listbox::t_disabled_check_listbox()
{
	SetCheckStyle(BS_AUTO3STATE);
}

// Draws the whole item, its check box too: MFC's PreDrawItem and DrawItem in one, with an icon in
// the place of the check box.
VA(0x004da060, 0x4e6)
void t_disabled_check_listbox::DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct)
{
	// Dead in retail (never read): DrawIconEx uses the check size. Loading a new icon
	// fetches both metrics again.
	static int icon_width = GetSystemMetrics(SM_CXSMICON);
	static int icon_height = GetSystemMetrics(SM_CYSMICON);

	CDC* pDC = CDC::FromHandle(lpDrawItemStruct->hDC);

	if (static_cast<LONG>(lpDrawItemStruct->itemID) >= 0 &&
		(lpDrawItemStruct->itemAction & (ODA_DRAWENTIRE | ODA_SELECT)))
	{
		bool fDisabled = !IsWindowEnabled() || !IsEnabled(lpDrawItemStruct->itemID);
		CRect rectItem = lpDrawItemStruct->rcItem;
		int cyItem = GetItemHeight(lpDrawItemStruct->itemID);

		COLORREF newBkColor = GetSysColor(COLOR_WINDOW);
		COLORREF oldBkColor = pDC->SetBkColor(newBkColor);

		CBrush brush(newBkColor);
		pDC->FillRect(rectItem, &brush);

		CSize const& sizeCheck = get_check_size();
		int nCheck = GetCheck(lpDrawItemStruct->itemID);
		HICON hIcon = get_check_icon(nCheck);

		draw_check_icon(pDC, rectItem, cyItem, hIcon, sizeCheck);
		rectItem.left = rectItem.left + sizeCheck.cx + 2;

		COLORREF newTextColor = fDisabled ?
			RGB(0x80, 0x80, 0x80) : GetSysColor(COLOR_WINDOWTEXT);
		if (newTextColor == newBkColor)
			newTextColor = RGB(0xC0, 0xC0, 0xC0);
		COLORREF oldTextColor = pDC->SetTextColor(newTextColor);

		if (!fDisabled && ((lpDrawItemStruct->itemState & ODS_SELECTED) != 0))
		{
			pDC->SetTextColor(GetSysColor(COLOR_HIGHLIGHTTEXT));
			pDC->SetBkColor(GetSysColor(COLOR_HIGHLIGHT));
		}

		CString strText;
		GetText(lpDrawItemStruct->itemID, strText);

		if (m_cyText == 0)
			CalcMinimumItemHeight();

		pDC->ExtTextOut(rectItem.left,
			rectItem.top + maximum(0, (cyItem - m_cyText) / 2),
			ETO_OPAQUE, &rectItem, strText, strText.GetLength(), NULL);

		pDC->SetTextColor(oldTextColor);
		pDC->SetBkColor(oldBkColor);
	}

	if ((lpDrawItemStruct->itemAction & ODA_FOCUS) != 0)
	{
		CRect rectItem = lpDrawItemStruct->rcItem;

		rectItem.left = rectItem.left + get_check_size().cx + 2;
		pDC->DrawFocusRect(&rectItem);
	}
}

// MFC's CCheckListBox would draw its own check box first: here DrawItem draws everything.
VA(0x004da580, 0x36)
BOOL t_disabled_check_listbox::OnChildNotify(UINT message, WPARAM wParam, LPARAM lParam, LRESULT* pResult)
{
	if (message == WM_DRAWITEM)
	{
		DrawItem(reinterpret_cast<LPDRAWITEMSTRUCT>(lParam));
		return TRUE;
	}
	return CCheckListBox::OnChildNotify(message, wParam, lParam, pResult);
}

VA(0x004da5c0, 0x4a)
int t_disabled_check_listbox::get_checked_count()
{
	int count = 0;

	for (int i = 0; i < GetCount(); i++)
	{
		if (GetCheck(i) == k_checked)
			count++;
	}
	return count;
}

VA(0x004da610, 0x4a)
int t_disabled_check_listbox::get_disabled_count()
{
	int count = 0;

	for (int i = 0; i < GetCount(); i++)
	{
		if (GetCheck(i) == k_disabled)
			count++;
	}
	return count;
}

VA(0x004da660, 0x13)
bool t_disabled_check_listbox::is_checked(int index)
{
	return GetCheck(index) == k_checked;
}

VA(0x004da680, 0x17)
bool t_disabled_check_listbox::is_disabled(int index)
{
	return GetCheck(index) == k_disabled;
}

VA(0x004da6a0, 0xf)
void t_disabled_check_listbox::set_checked(int index)
{
	SetCheck(index, k_checked);
}

VA(0x004da6b0, 0xf)
void t_disabled_check_listbox::set_disabled(int index)
{
	SetCheck(index, k_disabled);
}

VA(0x004da6c0, 0xf)
void t_disabled_check_listbox::set_unchecked(int index)
{
	SetCheck(index, k_unchecked);
}
