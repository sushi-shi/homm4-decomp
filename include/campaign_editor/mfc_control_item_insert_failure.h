#ifndef MFC_CONTROL_ITEM_INSERT_FAILURE_H
#define MFC_CONTROL_ITEM_INSERT_FAILURE_H

#include <stdexcept>
#include <string>

// What the editor's dialogs do with MFC's controls: items of list and combo boxes with their data,
// and the text of a window as a std::string or as a number.
//
// Evidence: the names of the two exception classes stand in the type information. The names of the
// file and of all functions are ours.

// A list or combo box did not take a new item.
class t_mfc_control_item_insert_failure_base : public std::runtime_error
{
public:
	// Chosen, not proven: the empty text. A debug build may have named the control here.
	t_mfc_control_item_insert_failure_base()
		: std::runtime_error(build_message(""))
	{
	}

private:
	static std::string build_message(char const* control_name);
};

// Evidence: the class has no constructor of its own. The one that the compiler makes stands
// behind the function that first throws the exception, where a member of a template would
// stand at the object's end.
template <class t_control>
class t_mfc_control_item_insert_failure : public t_mfc_control_item_insert_failure_base
{
};

// Adds an item with its data and returns its index.
int         insert_item(CComboBox& box, std::string const& text, DWORD data);
int         insert_item(CListBox& box, std::string const& text, DWORD data);
int         insert_item(CListBox& box, int index, std::string const& text, DWORD data);
// The index of the first item with this data, or -1.
int         find_item(CComboBox const& box, DWORD data);
int         find_item(CListBox const& box, DWORD data);
std::string get_item_text(CComboBox const& box, int index);
std::string get_item_text(CListBox const& box, int index);
// Selects the first item with this data, or none.
void        select_item(CComboBox& box, DWORD data);
void        select_item(CListBox& box, DWORD data);

std::string get_window_text(CWnd const& window);
void        set_window_text(CWnd& window, std::string const& text);
int         get_window_int(CWnd const& window);
// The number in the window, brought into the range.
int         get_window_int(CWnd const& window, int minimum, int maximum);
void        set_window_int(CWnd& window, int value);
// Writes the nearest number of the range into the window if its number lies outside.
void        limit_window_int(CWnd& window, int minimum, int maximum);

// Puts the control where the dialog's item stands and destroys the item: the resource holds a
// placeholder for a control that the dialog creates itself.
void replace_dlg_item(CWnd& dialog, int id, CWnd& control);

#endif
