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

int insert_item(CComboBox& box, std::string const& text, DWORD data)
{
	int index = box.AddString(text.c_str());

	if (index == CB_ERR || index == CB_ERRSPACE)
		throw t_mfc_control_item_insert_failure<CComboBox>();
	box.SetItemData(index, data);
	return index;
}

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

std::string get_item_text(CComboBox const& box, int index)
{
	int                 length = box.GetLBTextLen(index);
	t_owned_array<char> buffer(new char[length + 1]);

	box.GetLBText(index, buffer.get());
	return std::string(buffer.get(), length);
}

void select_item(CComboBox& box, DWORD data)
{
	box.SetCurSel(find_item(box, data));
}

int insert_item(CListBox& box, std::string const& text, DWORD data)
{
	int index = box.AddString(text.c_str());

	if (index == LB_ERR || index == LB_ERRSPACE)
		throw t_mfc_control_item_insert_failure<CListBox>();
	box.SetItemData(index, data);
	return index;
}

int insert_item(CListBox& box, int index, std::string const& text, DWORD data)
{
	index = box.InsertString(index, text.c_str());
	if (index == LB_ERR || index == LB_ERRSPACE)
		throw t_mfc_control_item_insert_failure<CListBox>();
	box.SetItemData(index, data);
	return index;
}

std::string get_item_text(CListBox const& box, int index)
{
	int                 length = box.GetTextLen(index);
	t_owned_array<char> buffer(new char[length + 1]);

	box.GetText(index, buffer.get());
	return std::string(buffer.get(), length);
}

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

void set_window_int(CWnd& window, int value)
{
	window.SetWindowText(format_string("%d", value).c_str());
}

int get_window_int(CWnd const& window)
{
	CString text;

	window.GetWindowText(text);
	return atoi(text);
}

void limit_window_int(CWnd& window, int minimum, int maximum)
{
	int value = get_window_int(window);

	if (value < minimum || value > maximum)
		set_window_int(window, value < minimum ? minimum : maximum);
}

int get_window_int(CWnd const& window, int minimum, int maximum)
{
	int value = get_window_int(window);

	if (value < minimum)
		return minimum;
	if (value > maximum)
		return maximum;
	return value;
}

void replace_dlg_item(CWnd& dialog, int id, CWnd& control)
{
	CWnd* item = dialog.GetDlgItem(id);
	CRect rect;

	item->GetWindowRect(&rect);
	dialog.ScreenToClient(&rect);
	control.SetWindowPos(item, rect.left, rect.top, rect.Width(), rect.Height(), 0);
	item->DestroyWindow();
}
