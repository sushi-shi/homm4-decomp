#include "stdafx.h"

#include "adv_object_palette_metagroup_page.h"

#include <memory>
#include <stdexcept>
#include <string>

#include "adv_object_palette.h"
#include "adv_object_palette_group.h"
#include "adv_object_palette_metagroup.h"
#include "campaign_editor_strings.h"
#include "edit_adv_object_palette_dialog.h"
#include "objective_toolkit.h"
#include "resource.h"

namespace
{
	// Evidence: SECListBoxEditorHelper handles WM_CHAR, Insert, Delete, Alt+Up, Alt+Down
	// and dragging at 0x683902 through 0x683b16. The editor paints the buttons at 0x685073,
	// relays mouse moves to the tooltips at 0x68578b and skips the blank row at 0x684d22.
	// 0x685723 sets four button flags in the order of the click handlers at 0x68536c.
	DWORD const k_open_on_char      = 0x002;
	DWORD const k_show_buttons      = 0x004;
	DWORD const k_show_tool_tips    = 0x008;
	DWORD const k_keyboard_commands = 0x010;
	DWORD const k_drag_items        = 0x020;
	DWORD const k_no_blank_item     = 0x040;
	DWORD const k_add_button        = 0x100;
	DWORD const k_delete_button     = 0x200;
	DWORD const k_move_up_button    = 0x400;
	DWORD const k_move_down_button  = 0x800;

	DWORD const k_listbox_flags = k_open_on_char | k_show_buttons | k_show_tool_tips | k_keyboard_commands
	                              | k_drag_items | k_no_blank_item | k_add_button | k_delete_button
	                              | k_move_up_button | k_move_down_button;
}

// The list of the palettes of a group. The key that opens an item opens the dialog for the palette.
class t_adv_object_palette_listbox : public SECListBoxEditor
{
public:
	t_adv_object_palette_listbox(t_adv_object_palette_listbox_client* client)
		: m_client(client)
	{
	}

	virtual void on_added(int index, CString text);
	virtual void on_moved(int old_index, int index, CString text, DWORD data);
	virtual BOOL on_removing(int index, CString text);
	virtual BOOL open_item(char key);

private:
	t_adv_object_palette_listbox_client* m_client;
}; // SIZE(t_adv_object_palette_listbox, 0x154)

// The list of the groups.
class t_adv_object_palette_group_listbox : public SECListBoxEditor
{
public:
	t_adv_object_palette_group_listbox(t_adv_object_palette_group_listbox_client* client)
		: m_client(client)
	{
	}

	virtual BOOL remove_item(int index);
	virtual void on_added(int index, CString text);
	virtual void on_moved(int old_index, int index, CString text, DWORD data);
	virtual BOOL on_removing(int index, CString text);

	// A double-click or a character typed without Ctrl opens a palette. Groups have no such dialog.
	virtual BOOL open_item(char key);

private:
	t_adv_object_palette_group_listbox_client* m_client;
}; // SIZE(t_adv_object_palette_group_listbox, 0x154)

VA(0x00430390, 0x6f)
void t_adv_object_palette_listbox::on_added(int index, CString text)
{
	m_client->on_inserted(*this, index);
	SECListBoxEditor::on_added(index, text);
}

VA(0x00430400, 0x7c)
void t_adv_object_palette_listbox::on_moved(int old_index, int index, CString text, DWORD data)
{
	m_client->on_moved(*this, old_index, index);
	SECListBoxEditor::on_moved(old_index, index, text, data);
}

VA(0x00430480, 0x7a)
BOOL t_adv_object_palette_listbox::on_removing(int index, CString text)
{
	BOOL result = SECListBoxEditor::on_removing(index, text);

	if (result)
		m_client->on_removing(*this, index);
	return result;
}

VA(0x00430500, 0x32)
BOOL t_adv_object_palette_listbox::open_item(char key)
{
	int index = get_listbox()->GetCurSel();

	if (index != LB_ERR)
		m_client->on_edit(*this, index);
	return FALSE;
}

VA(0x00430540, 0x2a)
BOOL t_adv_object_palette_group_listbox::remove_item(int index)
{
	BOOL result = SECListBoxEditor::remove_item(index);

	if (result)
		m_client->on_removed(*this, index);
	return result;
}

VA(0x00430570, 0x6e)
void t_adv_object_palette_group_listbox::on_added(int index, CString text)
{
	m_client->on_inserted(*this, index);
	SECListBoxEditor::on_added(index, text);
}

VA(0x004305e0, 0x7c)
void t_adv_object_palette_group_listbox::on_moved(int old_index, int index, CString text, DWORD data)
{
	m_client->on_moved(*this, old_index, index);
	SECListBoxEditor::on_moved(old_index, index, text, data);
}

VA(0x00430660, 0x7a)
BOOL t_adv_object_palette_group_listbox::on_removing(int index, CString text)
{
	BOOL result = SECListBoxEditor::on_removing(index, text);

	if (result)
		m_client->on_removing(*this, index);
	return result;
}

BOOL t_adv_object_palette_group_listbox::open_item(char key)
{
	return FALSE;
}

BEGIN_MESSAGE_MAP(t_adv_object_palette_metagroup_page, CPropertyPage)
	ON_LBN_SELCHANGE(IDC_PALETTE_GROUPS, on_group_selected)
	ON_BN_CLICKED(IDC_RESET_PALETTES, on_reset_button_clicked)
END_MESSAGE_MAP()

VA(0x004306f0, 0x237)
t_adv_object_palette_metagroup_page::t_adv_object_palette_metagroup_page(t_adv_object_palette_metagroup& metagroup,
                                                                         t_handler reset_handler)
	: m_metagroup(metagroup), m_reset_handler(reset_handler)
{
	m_palette_listbox.reset(new t_adv_object_palette_listbox(this));
	m_group_listbox.reset(new t_adv_object_palette_group_listbox(this));
	create_dialog_template(IDD_OBJECT_PALETTES, "object_palettes", m_template);
	m_psp.dwFlags |= PSP_DLGINDIRECT;
	m_psp.pResource = m_template.get();
}

VA(0x004309c0, 0xd6)
t_adv_object_palette_metagroup_page::~t_adv_object_palette_metagroup_page()
{
}

// Evidence: the table leads to 0x4326e0, where LINK keeps empty functions that are not
// inline. That of CWnd is inline and stands at 0x428460.
void t_adv_object_palette_metagroup_page::DoDataExchange(CDataExchange* pDX)
{
	CPropertyPage::DoDataExchange(pDX);
}

VA(0x00430aa0, 0x8a)
void t_adv_object_palette_metagroup_page::on_edit(t_adv_object_palette_listbox& listbox, int index)
{
	t_adv_object_palette_group&      group = m_metagroup.get_group(m_selected_group);
	t_edit_adv_object_palette_dialog dialog(this, group.get_palette(index));

	dialog.DoModal();
}

VA(0x00430b30, 0x159)
void t_adv_object_palette_metagroup_page::on_inserted(t_adv_object_palette_listbox& listbox, int index)
{
	t_adv_object_palette_group& group = m_metagroup.get_group(m_selected_group);
	CString                     name;

	m_palette_listbox->get_listbox()->GetText(index, name);

	std::auto_ptr<t_adv_object_palette> palette(new t_adv_object_palette(std::string(name)));

	group.insert(index, palette);
}

VA(0x00430c90, 0x153)
void t_adv_object_palette_metagroup_page::on_inserted(t_adv_object_palette_group_listbox& listbox, int index)
{
	CString name;

	m_group_listbox->get_listbox()->GetText(index, name);

	std::auto_ptr<t_adv_object_palette_group> group(new t_adv_object_palette_group(std::string(name)));

	m_metagroup.insert(index, group);
	m_selected_group = index;
	on_palettes_changed();
}

VA(0x00430df0, 0x20)
void t_adv_object_palette_metagroup_page::on_moved(t_adv_object_palette_listbox& listbox, int old_index,
                                                   int new_index)
{
	t_adv_object_palette_group& group = m_metagroup.get_group(m_selected_group);

	group.move(old_index, new_index);
}

VA(0x00430e10, 0x15)
void t_adv_object_palette_metagroup_page::on_moved(t_adv_object_palette_group_listbox& listbox, int old_index,
                                                   int new_index)
{
	m_metagroup.move(old_index, new_index);
}

VA(0x00430e30, 0xa8)
void t_adv_object_palette_metagroup_page::on_removed(t_adv_object_palette_group_listbox& listbox, int index)
{
	if (index >= m_group_listbox->get_listbox()->GetCount())
		index--;
	m_group_listbox->get_listbox()->SetCurSel(index);
	on_group_selected();
}

VA(0x00430ee0, 0x48)
void t_adv_object_palette_metagroup_page::on_removing(t_adv_object_palette_listbox& listbox, int index)
{
	t_adv_object_palette_group& group = m_metagroup.get_group(m_selected_group);

	group.remove(index);
}

VA(0x00430f30, 0x3d)
void t_adv_object_palette_metagroup_page::on_removing(t_adv_object_palette_group_listbox& listbox, int index)
{
	m_metagroup.remove(index);
}

VA(0x00430f70, 0x266)
BOOL t_adv_object_palette_metagroup_page::OnInitDialog()
{
	m_selected_group = -1;
	CPropertyPage::OnInitDialog();
	if (!m_group_listbox->attach(this, IDC_PALETTE_GROUPS, k_listbox_flags))
		throw std::runtime_error("");
	m_group_listbox->SetWindowText(k_palette_group_listbox_str.c_str());
	if (!m_palette_listbox->attach(this, IDC_PALETTES, k_listbox_flags))
		throw std::runtime_error("");
	m_palette_listbox->SetWindowText(k_palette_listbox_str.c_str());
	on_groups_changed();
	return TRUE;
}

VA(0x004311e0, 0x65)
void t_adv_object_palette_metagroup_page::on_group_selected()
{
	int index = m_group_listbox->get_listbox()->GetCurSel();

	if (index < m_metagroup.get_group_count() && index != m_selected_group)
	{
		m_selected_group = index;
		on_palettes_changed();
	}
}

// Fills the list of the groups again and selects the first.
VA(0x00431250, 0x1c2)
void t_adv_object_palette_metagroup_page::on_groups_changed()
{
	m_group_listbox->get_listbox()->ResetContent();

	int count = m_metagroup.get_group_count();

	if (count > 0)
	{
		CListBox* listbox = m_group_listbox->get_listbox();

		for (int i = 0; i < count; i++)
		{
			int item = listbox->AddString(m_metagroup.get_group(i).get_name().c_str());

			if (item == LB_ERR || item == LB_ERRSPACE)
				throw std::runtime_error("");
		}
		listbox->SetCurSel(0);
		m_selected_group = 0;
	}
	else
		m_selected_group = -1;
	on_palettes_changed();
}

// Fills the list of the palettes again. Without a selected group it is not shown.
VA(0x00431420, 0x207)
void t_adv_object_palette_metagroup_page::on_palettes_changed()
{
	m_palette_listbox->get_listbox()->ResetContent();
	if (m_selected_group >= 0 && m_selected_group < m_metagroup.get_group_count())
	{
		m_palette_listbox->ShowWindow(SW_SHOW);
		m_palette_listbox->get_listbox()->ShowWindow(SW_SHOW);

		t_adv_object_palette_group& group = m_metagroup.get_group(m_selected_group);
		int                         count = group.get_palette_count();

		if (count > 0)
		{
			CListBox* listbox = m_palette_listbox->get_listbox();

			for (int i = 0; i < count; i++)
			{
				int item = listbox->AddString(group.get_palette(i).get_name().c_str());

				if (item == LB_ERR || item == LB_ERRSPACE)
					throw std::runtime_error("");
			}
		}
	}
	else
	{
		m_palette_listbox->ShowWindow(SW_HIDE);
		m_palette_listbox->get_listbox()->ShowWindow(SW_HIDE);
	}
}

VA(0x00431630, 0x6c)
void t_adv_object_palette_metagroup_page::on_reset_button_clicked()
{
	CWaitCursor wait_cursor;

	m_reset_handler();
	on_groups_changed();
}
