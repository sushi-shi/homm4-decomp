#include "stdafx.h"

#include "mfc_control_item_insert_failure.h"

#include "format_string.h"
#include "owned_ptr.h"

// Chosen, not proven: an empty text in front of the control's name. The release build has the
// constant, with nothing in it.
static char const k_message_prefix[] = "";

VA(0x005f9a50, 0x1a6)
std::string t_mfc_control_item_insert_failure_base::build_message(char const* control_name)
{
	std::string result;

	result.reserve(strlen(control_name));
	result += k_message_prefix;
	result += control_name;
	return result;
}

VA(0x005f9c00, 0x68)
int insert_item(CComboBox& box, std::string const& text, DWORD data)
{
	int index = box.AddString(text.c_str());

	if (index == CB_ERR || index == CB_ERRSPACE)
		throw t_mfc_control_item_insert_failure<CComboBox>();
	box.SetItemData(index, data);
	return index;
}

VA(0x005fa000, 0x54)
int find_item(CComboBox const& box, DWORD data)
{
	int count = box.GetCount();

	for (int i = 0; i < count; i++)
	{
		if (box.GetItemData(i) == data)
			return i;
	}
	return CB_ERR;
}

VA(0x005fa060, 0xd4)
std::string get_item_text(CComboBox const& box, int index)
{
	int                 length = box.GetLBTextLen(index);
	t_owned_array<char> buffer(new char[length + 1]);

	box.GetLBText(index, buffer.get());
	return std::string(buffer.get(), length);
}

VA(0x005fa140, 0x5a)
void select_item(CComboBox& box, DWORD data)
{
	box.SetCurSel(find_item(box, data));
}

VA(0x005fa1a0, 0x68)
int insert_item(CListBox& box, std::string const& text, DWORD data)
{
	int index = box.AddString(text.c_str());

	if (index == LB_ERR || index == LB_ERRSPACE)
		throw t_mfc_control_item_insert_failure<CListBox>();
	box.SetItemData(index, data);
	return index;
}

VA(0x005fa440, 0x6b)
int insert_item(CListBox& box, int index, std::string const& text, DWORD data)
{
	index = box.InsertString(index, text.c_str());
	if (index == LB_ERR || index == LB_ERRSPACE)
		throw t_mfc_control_item_insert_failure<CListBox>();
	box.SetItemData(index, data);
	return index;
}

VA(0x005fa4b0, 0xd4)
std::string get_item_text(CListBox const& box, int index)
{
	int                 length = box.GetTextLen(index);
	t_owned_array<char> buffer(new char[length + 1]);

	box.GetText(index, buffer.get());
	return std::string(buffer.get(), length);
}

VA(0x005fa590, 0x54)
int find_item(CListBox const& box, DWORD data)
{
	int count = box.GetCount();

	for (int i = 0; i < count; i++)
	{
		if (box.GetItemData(i) == data)
			return i;
	}
	return LB_ERR;
}

VA(0x005fa5f0, 0x5a)
void select_item(CListBox& box, DWORD data)
{
	box.SetCurSel(find_item(box, data));
}

VA(0x005fa650, 0x111)
std::string get_window_text(CWnd const& window)
{
	CString text;

	window.GetWindowText(text);
	return static_cast<LPCTSTR>(text);
}

VA(0x005fa770, 0x13)
void set_window_text(CWnd& window, std::string const& text)
{
	window.SetWindowText(text.c_str());
}

VA(0x005fa790, 0x8c)
void set_window_int(CWnd& window, int value)
{
	window.SetWindowText(format_string("%d", value).c_str());
}

VA(0x005fa820, 0x64)
int get_window_int(CWnd const& window)
{
	CString text;

	window.GetWindowText(text);
	return atoi(text);
}

VA(0x005fa890, 0x31)
void limit_window_int(CWnd& window, int minimum, int maximum)
{
	int value = get_window_int(window);

	if (value < minimum || value > maximum)
		set_window_int(window, value < minimum ? minimum : maximum);
}

VA(0x005fa8d0, 0x20)
int get_window_int(CWnd const& window, int minimum, int maximum)
{
	int value = get_window_int(window);

	if (value < minimum)
		return minimum;
	if (value > maximum)
		return maximum;
	return value;
}

VA(0x005fa8f0, 0x5d)
void replace_dlg_item(CWnd& dialog, int id, CWnd& control)
{
	CWnd* item = dialog.GetDlgItem(id);
	CRect rect;

	item->GetWindowRect(&rect);
	dialog.ScreenToClient(&rect);
	control.SetWindowPos(item, rect.left, rect.top, rect.Width(), rect.Height(), 0);
	item->DestroyWindow();
}
