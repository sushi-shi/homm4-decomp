#include "stdafx.h"

#include "mfc_control_item_insert_failure.h"

#include "format_string.h"
#include "owned_ptr.h"

// Ours, not proven: an empty text in front of the control's name. The release build has the
// constant, with nothing in it.
static char const k_message_prefix[] = "";

std::string t_mfc_control_item_insert_failure_base::build_message(char const* control_name)
{
	std::string result;

	result.reserve(strlen(control_name));
	result += k_message_prefix;
	result += control_name;
	return result;
}

i32 insert_item(CComboBox& box, std::string const& text, DWORD data)
{
	i32 index = box.AddString(text.c_str());

	if (index == CB_ERR || index == CB_ERRSPACE)
		throw t_mfc_control_item_insert_failure<CComboBox>();
	box.SetItemData(index, data);
	return index;
}

i32 find_item(CComboBox const& box, DWORD data)
{
	i32 count = box.GetCount();

	for (i32 i = 0; i < count; i++)
	{
		if (box.GetItemData(i) == data)
			return i;
	}
	return CB_ERR;
}

std::string get_item_text(CComboBox const& box, i32 index)
{
	i32                 length = box.GetLBTextLen(index);
	t_owned_array<char> buffer(new char[length + 1]);

	box.GetLBText(index, buffer.get());
	return std::string(buffer.get(), length);
}

void select_item(CComboBox& box, DWORD data)
{
	box.SetCurSel(find_item(box, data));
}

i32 insert_item(CListBox& box, std::string const& text, DWORD data)
{
	i32 index = box.AddString(text.c_str());

	if (index == LB_ERR || index == LB_ERRSPACE)
		throw t_mfc_control_item_insert_failure<CListBox>();
	box.SetItemData(index, data);
	return index;
}

i32 insert_item(CListBox& box, i32 index, std::string const& text, DWORD data)
{
	index = box.InsertString(index, text.c_str());
	if (index == LB_ERR || index == LB_ERRSPACE)
		throw t_mfc_control_item_insert_failure<CListBox>();
	box.SetItemData(index, data);
	return index;
}

std::string get_item_text(CListBox const& box, i32 index)
{
	i32                 length = box.GetTextLen(index);
	t_owned_array<char> buffer(new char[length + 1]);

	box.GetText(index, buffer.get());
	return std::string(buffer.get(), length);
}

i32 find_item(CListBox const& box, DWORD data)
{
	i32 count = box.GetCount();

	for (i32 i = 0; i < count; i++)
	{
		if (box.GetItemData(i) == data)
			return i;
	}
	return LB_ERR;
}

void select_item(CListBox& box, DWORD data)
{
	box.SetCurSel(find_item(box, data));
}

std::string get_window_text(CWnd const& window)
{
	CString text;

	window.GetWindowText(text);
	return static_cast<LPCTSTR>(text);
}

void set_window_text(CWnd& window, std::string const& text)
{
	window.SetWindowText(text.c_str());
}

void set_window_int(CWnd& window, i32 value)
{
	window.SetWindowText(format_string("%d", value).c_str());
}

i32 get_window_int(CWnd const& window)
{
	CString text;

	window.GetWindowText(text);
	return atoi(text);
}

void limit_window_int(CWnd& window, i32 minimum, i32 maximum)
{
	i32 value = get_window_int(window);

	if (value < minimum || value > maximum)
		set_window_int(window, value < minimum ? minimum : maximum);
}

i32 get_window_int(CWnd const& window, i32 minimum, i32 maximum)
{
	i32 value = get_window_int(window);

	if (value < minimum)
		return minimum;
	if (value > maximum)
		return maximum;
	return value;
}

void replace_dlg_item(CWnd& dialog, i32 id, CWnd& control)
{
	CWnd* item = dialog.GetDlgItem(id);
	CRect rect;

	item->GetWindowRect(&rect);
	dialog.ScreenToClient(&rect);
	control.SetWindowPos(item, rect.left, rect.top, rect.Width(), rect.Height(), 0);
	item->DestroyWindow();
}
