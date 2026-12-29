#include "stdafx.h"

#include "linked_object_link_pane.h"

#include "constructor_failure.h"
#include "dialog_template_data.h"
#include "edit_adv_object_context.h"
#include "editor_linked_object.h"
#include "enum_operators.h"
#include "resource.h"

BEGIN_MESSAGE_MAP(t_linked_object_link_pane, CDialog)
	ON_BN_CLICKED(IDC_LINK_NONE, on_link_none_clicked)
	ON_BN_CLICKED(IDC_LINK_PLAYER, on_link_player_clicked)
	ON_BN_CLICKED(IDC_LINK_TOWN, on_link_town_clicked)
	ON_WM_SETFOCUS()
END_MESSAGE_MAP()

VA(0x005ca650, 0x1e4)
t_linked_object_link_pane::t_linked_object_link_pane(CWnd* parent, t_editor_linked_object& object,
                                                     t_edit_adv_object_context const& context)
	: m_context(context), m_object(object)
{
	create_dialog_template(IDD_LINKED_OBJECT_LINK, "linked_object_link", m_dialog_template);
	if (!CreateIndirect(m_dialog_template.get(), parent))
		throw t_constructor_failure<t_linked_object_link_pane>();
}

VA(0x005ca900, 0x64)
void t_linked_object_link_pane::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_LINK_NONE, m_none_button);
	DDX_Control(pDX, IDC_LINK_TOWN_NAME, m_town_box);
	DDX_Control(pDX, IDC_LINK_TOWN, m_town_button);
	DDX_Control(pDX, IDC_LINK_PLAYER_COLOR, m_player_box);
	DDX_Control(pDX, IDC_LINK_PLAYER, m_player_button);
}

VA(0x005ca970, 0x1f4)
BOOL t_linked_object_link_pane::OnInitDialog()
{
	CDialog::OnInitDialog();

	t_random_object_link_type link_type = m_object.get_link_type();
	t_editor_name_set const&  towns = m_context.get_town_names();

	if (towns.empty())
	{
		if (link_type == k_link_town)
			link_type = k_link_none;
		m_town_button.EnableWindow(FALSE);
	}
	else
	{
		for (t_editor_name_set::const_iterator town = towns.begin(); town != towns.end(); ++town)
			m_town_box.AddString((*town).c_str());
		if (m_town_box.SelectString(-1, m_object.get_linked_town_name().c_str()) == CB_ERR)
			m_town_box.SetCurSel(0);
	}
	for (t_player_color player = k_player_red; player < k_max_players; enum_incr(player))
	{
		std::string name = get_player_color_name(player);
		int         index = m_player_box.AddString(name.c_str());

		m_player_box.SetItemData(index, player);
		if (player == m_object.get_linked_player())
			m_player_box.SetCurSel(index);
	}
	if (m_object.get_linked_player() == k_player_gray)
		m_player_box.SetCurSel(0);

	switch (link_type)
	{
		case k_link_town:
			m_town_button.SetCheck(BST_CHECKED);
			m_player_box.EnableWindow(FALSE);
			m_town_box.EnableWindow();
			break;
		case k_link_player:
			m_player_button.SetCheck(BST_CHECKED);
			m_player_box.EnableWindow();
			m_town_box.EnableWindow(FALSE);
			break;
		case k_link_none:
			m_none_button.SetCheck(BST_CHECKED);
			m_player_box.EnableWindow(FALSE);
			m_town_box.EnableWindow(FALSE);
			break;
	}
	return FALSE;
}

VA(0x005caca0, 0x20d)
bool t_linked_object_link_pane::apply()
{
	bool changed = false;

	if (m_town_button.GetCheck() != BST_UNCHECKED)
	{
		if (m_object.get_link_type() != k_link_town)
			changed = true;

		int index = m_town_box.GetCurSel();

		if (index < 0)
			index = 0;

		CString name;

		m_town_box.GetLBText(index, name);
		if (m_object.get_linked_town_name() != static_cast<char const*>(name))
			changed = true;
		m_object.set_linked_town_name(static_cast<char const*>(name));
	}
	else if (m_player_button.GetCheck() != BST_UNCHECKED)
	{
		if (m_object.get_link_type() != k_link_player)
			changed = true;

		int index = m_player_box.GetCurSel();

		if (index < 0)
			index = 0;

		t_player_color player = static_cast<t_player_color>(m_player_box.GetItemData(index));

		if (player != m_object.get_linked_player())
			changed = true;
		m_object.set_linked_player(player);
	}
	else
	{
		if (m_object.get_link_type() != k_link_none)
			changed = true;
		m_object.set_link_type(k_link_none);
	}
	return changed;
}

VA(0x005caeb0, 0x39)
void t_linked_object_link_pane::on_link_none_clicked()
{
	if (m_none_button.GetCheck() != BST_UNCHECKED)
	{
		m_player_box.EnableWindow(FALSE);
		m_town_box.EnableWindow(FALSE);
	}
}

VA(0x005caef0, 0x39)
void t_linked_object_link_pane::on_link_player_clicked()
{
	if (m_player_button.GetCheck() != BST_UNCHECKED)
	{
		m_player_box.EnableWindow();
		m_town_box.EnableWindow(FALSE);
	}
}

VA(0x005caf30, 0x39)
void t_linked_object_link_pane::on_link_town_clicked()
{
	if (m_town_button.GetCheck() != BST_UNCHECKED)
	{
		m_player_box.EnableWindow(FALSE);
		m_town_box.EnableWindow();
	}
}

VA(0x005caf70, 0x59)
void t_linked_object_link_pane::OnSetFocus(CWnd* pOldWnd)
{
	if (m_none_button.GetCheck() != BST_UNCHECKED)
		m_none_button.SetFocus();
	else if (m_town_button.GetCheck() != BST_UNCHECKED)
		m_town_button.SetFocus();
	else
		m_player_button.SetFocus();
}
