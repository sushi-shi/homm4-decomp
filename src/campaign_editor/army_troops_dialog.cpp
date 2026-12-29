#include "stdafx.h"

#include "army_troops_dialog.h"

#include "campaign_editor_strings.h"
#include "constructor_failure.h"
#include "edit_script_context_info.h"
#include "edit_creature_stack.h"
#include "edit_hero.h"
#include "editor_army_stack_visitor.h"
#include "editor_creature_stack.h"
#include "editor_hero.h"
#include "external_string.h"
#include "get_editor_army_stack_description.h"
#include "mfc_control_item_insert_failure.h"
#include "resource.h"

namespace
{
	class t_stack_editor : public t_editor_army_stack_visitor
	{
	public:
		t_stack_editor(CWnd* parent, t_edit_script_context_info const& context)
			: m_parent(parent), m_context(context)
		{
		}

		bool edit(t_editor_army_stack& stack) // true if the stack was changed
		{
			m_changed = false;
			stack.accept(*this);
			return m_changed;
		}

		virtual void visit(t_editor_creature_stack& stack);
		virtual void visit(t_editor_hero& hero);

	private:
		CWnd*                            m_parent;
		t_edit_script_context_info const& m_context;
		bool                             m_changed;
	}; // SIZE(t_stack_editor, 0x10)

	VA(0x0044ec60, 0x16)
	void t_stack_editor::visit(t_editor_creature_stack& stack)
	{
		m_changed = edit_creature_stack(m_parent, stack);
	}

	VA(0x0044ec80, 0xe1)
	void t_stack_editor::visit(t_editor_hero& hero)
	{
		m_changed = edit_hero(m_parent, hero, m_context, "");
	}

	VA(0x0044ed70, 0x158)
	std::string get_description(t_editor_army_stack const* stack)
	{
		if (stack == NULL)
			return k_empty_slot_str;
		return get_editor_army_stack_description(*stack);
	}

	bool has_stacks(t_editor_army_troops const& troops)
	{
		for (int slot = 0; slot < t_editor_army_troops::k_stack_count; slot++)
			if (troops.get_stack(slot) != NULL)
				return true;
		return false;
	}

	void set_item_text(CListBox& box, int index, std::string const& text)
	{
		int selected_index = box.GetCurSel();

		insert_item(box, index, text, 0);
		if (index == selected_index)
			box.SetCurSel(index);
		box.DeleteString(index + 1);
	}
}

VA(0x0044eed0, 0x4d)
BOOL t_army_troops_listbox::BeginDrag(CPoint pt)
{
	int index = ItemFromPt(pt);

	return index != LB_ERR && m_client.can_drag(*this, index) && t_drag_listbox::BeginDrag(pt);
}

VA(0x0044ef20, 0x6f)
void t_army_troops_listbox::Dropped(int nSrcIndex, CPoint pt)
{
	if (nSrcIndex != LB_ERR && !m_client.can_drag(*this, nSrcIndex))
	{
		DrawInsert(-1);
		return;
	}
	t_drag_listbox::Dropped(nSrcIndex, pt);
	if (nSrcIndex == LB_ERR)
		return;

	int destination = ItemFromPt(pt);

	if (destination != LB_ERR && destination != nSrcIndex)
		m_client.on_dropped(*this, nSrcIndex, destination);
}

BEGIN_MESSAGE_MAP(t_army_troops_dialog, CDialog)
	ON_LBN_DBLCLK(IDC_ARMY_TROOPS_LIST, on_list_double_clicked)
	ON_COMMAND(ID_NEW_CREATURE_STACK, on_new_creature_stack)
	ON_BN_CLICKED(IDC_NEW_EDIT_BUTTON, on_new_edit_clicked)
	ON_COMMAND(ID_NEW_HERO, on_new_hero)
	ON_BN_CLICKED(IDC_REMOVE_BUTTON, on_remove_clicked)
	ON_BN_CLICKED(IDC_REMOVE_ALL_BUTTON, on_remove_all_clicked)
	ON_LBN_SELCHANGE(IDC_ARMY_TROOPS_LIST, on_selection_changed)
	ON_WM_ENABLE()
	ON_WM_VKEYTOITEM()
END_MESSAGE_MAP()

VA(0x0044efa0, 0x256)
t_army_troops_dialog::t_army_troops_dialog(t_army_troops_dialog_client* client, UINT id, CWnd* parent,
                                           t_editor_army_troops& troops, t_edit_script_context_info const& context,
                                           bool only_creatures)
	: m_client(client), m_troops(troops), m_context(context), m_only_creatures(only_creatures), m_listbox(*this)
{
	create_dialog_template(id, "army_troops", m_template);
	if (!CreateIndirect(m_template.get(), parent))
		throw t_constructor_failure<t_army_troops_dialog>();
}

VA(0x0044f400, 0x24c)
t_army_troops_dialog::t_army_troops_dialog(UINT id, CWnd* parent, t_editor_army_troops& troops,
                                           t_edit_script_context_info const& context, bool only_creatures)
	: m_client(NULL), m_troops(troops), m_context(context), m_only_creatures(only_creatures), m_listbox(*this)
{
	create_dialog_template(id, "army_troops", m_template);
	if (!CreateIndirect(m_template.get(), parent))
		throw t_constructor_failure<t_army_troops_dialog>();
}

VA(0x0044f650, 0x12d)
t_army_troops_dialog::~t_army_troops_dialog()
{
}

VA(0x0044f780, 0x66)
void t_army_troops_dialog::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_ARMY_TROOPS_LIST, m_listbox);
	DDX_Control(pDX, IDC_NEW_EDIT_BUTTON, m_new_edit_button);
	DDX_Control(pDX, IDC_REMOVE_BUTTON, m_remove_button);
	DDX_Control(pDX, IDC_REMOVE_ALL_BUTTON, m_remove_all_button);
	if (pDX->m_bSaveAndValidate)
		m_troops = m_stacks;
}

VA(0x0044f7f0, 0x90)
BOOL t_army_troops_dialog::OnInitDialog()
{
	m_stacks = m_troops;
	CDialog::OnInitDialog();
	fill_list();
	split_button_text();
	set_window_text(m_new_edit_button, m_new_text);
	m_new_edit_button.EnableWindow(false);
	m_remove_button.EnableWindow(false);
	m_remove_all_button.EnableWindow(has_stacks(m_stacks));
	return true;
}

VA(0x0044f880, 0x5)
bool t_army_troops_dialog::can_drag(t_army_troops_listbox& listbox, int index)
{
	return true;
}

// The table has both texts of the button, "new" and "edit", in one.
VA(0x0044f890, 0x1ee)
void t_army_troops_dialog::split_button_text()
{
	std::string text;

	get_window_text(m_new_edit_button).swap(text);

	std::string::size_type end = text.find('\n');

	std::string(text, 0, end).swap(m_new_text);
	text.erase(0, end + 1);
	text.swap(m_edit_text);
}

VA(0x0044fa80, 0x5a)
void t_army_troops_dialog::on_list_double_clicked()
{
	int index = m_listbox.GetCurSel();

	if (index == LB_ERR)
		return;
	if (m_stacks.get_stack(index) != NULL)
		edit_stack();
	else
	{
		CPoint position;

		if (GetCursorPos(&position))
			create_stack(position.x, position.y);
	}
}

VA(0x0044fae0, 0x124)
void t_army_troops_dialog::edit_stack()
{
	int                  index = m_listbox.GetCurSel();
	t_editor_army_stack* stack = m_stacks.get_stack(index);
	t_stack_editor       editor(this, m_context);

	if (editor.edit(*stack))
	{
		set_item_text(m_listbox, index, get_description(m_stacks.get_stack(index)));
		notify_client();
	}
}

VA(0x0044fc20, 0x2c)
void t_army_troops_dialog::on_dropped(t_army_troops_listbox& listbox, int source, int destination)
{
	m_stacks.move_stack(source, destination);
	notify_client();
}

VA(0x0044fc50, 0x172)
void t_army_troops_dialog::create_stack(int x, int y)
{
	if (m_only_creatures)
		set_selected_stack(std::auto_ptr<t_editor_army_stack>(create_creature_stack(this).release()));
	else
	{
		CMenu menu;

		if (menu.CreatePopupMenu() && menu.AppendMenu(MF_STRING, ID_NEW_CREATURE_STACK, k_new_stack_menu_creature_str.c_str())
		    && menu.AppendMenu(MF_STRING, ID_NEW_HERO, k_new_stack_menu_hero_str.c_str()))
			menu.TrackPopupMenu(TPM_LEFTALIGN, x, y, this);
	}
}

VA(0x0044fdd0, 0x7d)
void t_army_troops_dialog::on_new_creature_stack()
{
	set_selected_stack(std::auto_ptr<t_editor_army_stack>(create_creature_stack(this).release()));
}

VA(0x0044fe50, 0x58)
void t_army_troops_dialog::on_new_edit_clicked()
{
	int index = m_listbox.GetCurSel();

	if (m_stacks.get_stack(index) != NULL)
		edit_stack();
	else
	{
		CRect rect;

		m_new_edit_button.GetWindowRect(&rect);
		create_stack(rect.left, rect.bottom);
	}
}

VA(0x0044feb0, 0xf0)
void t_army_troops_dialog::on_new_hero()
{
	set_selected_stack(std::auto_ptr<t_editor_army_stack>(create_hero(this, m_context, "").release()));
}

VA(0x0044ffa0, 0x113)
void t_army_troops_dialog::on_remove_clicked()
{
	int index = m_listbox.GetCurSel();

	m_stacks.release_stack(index);
	set_item_text(m_listbox, index, k_empty_slot_str);
	notify_client();
	set_window_text(m_new_edit_button, m_new_text);
	m_remove_button.EnableWindow(false);
	m_remove_all_button.EnableWindow(has_stacks(m_stacks));
}

VA(0x004500f0, 0x105)
void t_army_troops_dialog::on_remove_all_clicked()
{
	for (int i = 0; i < t_editor_army_troops::k_stack_count; i++)
	{
		if (m_stacks.get_stack(i) != NULL)
		{
			m_stacks.release_stack(i);
			set_item_text(m_listbox, i, k_empty_slot_str);
		}
	}
	notify_client();
	set_window_text(m_new_edit_button, m_new_text);
	m_remove_button.EnableWindow(false);
	m_remove_all_button.EnableWindow(false);
}

VA(0x00450200, 0x8f)
void t_army_troops_dialog::on_selection_changed()
{
	int                index = m_listbox.GetCurSel();
	std::string const* text;

	if (index != LB_ERR)
	{
		if (m_stacks.get_stack(index) != NULL)
		{
			text = &m_edit_text;
			m_remove_button.EnableWindow(true);
		}
		else
		{
			text = &m_new_text;
			m_remove_button.EnableWindow(false);
		}
		m_new_edit_button.EnableWindow(true);
	}
	else
	{
		text = &m_new_text;
		m_new_edit_button.EnableWindow(false);
		m_remove_button.EnableWindow(false);
	}
	set_window_text(m_new_edit_button, *text);
}

// A disabled dialog shows an army without stacks.
VA(0x00450290, 0x18b)
void t_army_troops_dialog::OnEnable(BOOL enable)
{
	m_listbox.EnableWindow(enable);
	m_listbox.ResetContent();
	if (enable)
		m_stacks = m_troops;
	else
		m_stacks = t_editor_army_troops();
	notify_client();
	fill_list();
	set_window_text(m_new_edit_button, m_new_text);
	m_new_edit_button.EnableWindow(false);
	m_remove_button.EnableWindow(false);
	m_remove_all_button.EnableWindow(has_stacks(m_stacks));
}

VA(0x00450420, 0x58)
int t_army_troops_dialog::OnVKeyToItem(UINT nKey, CListBox* pListBox, UINT nIndex)
{
	if (nKey == VK_DELETE)
	{
		int index = m_listbox.GetCurSel();

		if (index != LB_ERR && m_stacks.get_stack(index) != NULL)
		{
			on_remove_clicked();
			return -2; // the list box does nothing more with the key
		}
	}
	return CDialog::OnVKeyToItem(nKey, pListBox, nIndex);
}

VA(0x00450480, 0x14b)
void t_army_troops_dialog::set_selected_stack(std::auto_ptr<t_editor_army_stack> stack)
{
	if (stack.get() == NULL)
		return;

	int index = m_listbox.GetCurSel();

	m_stacks.set_stack(index, stack);
	set_item_text(m_listbox, index, get_description(m_stacks.get_stack(index)));
	notify_client();
	set_window_text(m_new_edit_button, m_edit_text);
	m_remove_button.EnableWindow(true);
	m_remove_all_button.EnableWindow(true);
}

VA(0x00450630, 0x97)
void t_army_troops_dialog::fill_list()
{
	for (int i = 0; i < t_editor_army_troops::k_stack_count; i++)
		insert_item(m_listbox, get_description(m_stacks.get_stack(i)), 0);
}
