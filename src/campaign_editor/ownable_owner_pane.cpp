#include "stdafx.h"

#include "ownable_owner_pane.h"

#include "campaign_editor_strings.h"
#include "capitalize.h"
#include "constructor_failure.h"
#include "dialog_template_data.h"
#include "edit_adv_object_context.h"
#include "enum_operators.h"
#include "replace_keywords.h"
#include "resource.h"

namespace
{
	int const k_player_button_ids[k_max_players] = {
		IDC_OWNER_RED, IDC_OWNER_BLUE, IDC_OWNER_GREEN, IDC_OWNER_ORANGE, IDC_OWNER_PURPLE, IDC_OWNER_TEAL
	};
	// Evidence: an empty text of its own behind the numbers of the buttons, not the one that all
	// objects share. The name is ours.
	char const k_missing_button_message[] = "";

	// The first button is that for no player. The name is ours.
	int const k_no_player_button = 0;

	// The buttons stand in the order of the players, behind the one for no player.
	//
	// Chosen for the match, not proven: the two conversions and the local in get_button.
	//
	// Evidence: 0x00615ac0 keeps the button number in eax until both paths meet.
	// Returning the expression directly stores zero in the DDX variable immediately.
	inline int get_button(t_player_color player)
	{
		int button;

		if (player == k_player_gray)
			button = k_no_player_button;
		else
			button = player + 1;
		return button;
	}

	inline t_player_color get_player(int button)
	{
		if (button == k_no_player_button)
			return k_player_gray;
		return static_cast<t_player_color>(button - 1);
	}
}

VA(0x00615360, 0x515)
t_ownable_owner_pane::t_ownable_owner_pane(CWnd* parent, t_player_color& owner, t_edit_adv_object_context const& context)
	: m_owner(owner), m_context(context)
{
	t_dialog_template_data data(IDD_OWNABLE_OWNER);

	translate(data, "ownable_owner");

	t_vector_set<char> mnemonics;

	get_mnemonics(data).swap(mnemonics);
	for (t_player_color player = k_player_red; player < k_max_players; enum_incr(player))
	{
		int item = t_dialog_template_data::find_item(data, k_player_button_ids[player]);

		if (item == t_dialog_template_data::k_no_item)
			throw std::runtime_error(k_missing_button_message);

		std::string text;

		capitalize(get_player_color_name(player)).swap(text);
		add_mnemonic(text, mnemonics).swap(text);
		replace_keywords(k_player_name_fmt_str, "%color", text).swap(text);
		data.set_item_text(item, text);
	}
	data.create_template(m_dialog_template);
	if (!CreateIndirect(m_dialog_template.get(), parent))
		throw t_constructor_failure<t_ownable_owner_pane>();
}

VA(0x00615ac0, 0xc8)
void t_ownable_owner_pane::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_OWNER_NO_PLAYER, m_no_player_button);
	DDX_Control(pDX, IDC_OWNER_RED, m_red_button);
	DDX_Control(pDX, IDC_OWNER_BLUE, m_blue_button);
	DDX_Control(pDX, IDC_OWNER_GREEN, m_green_button);
	DDX_Control(pDX, IDC_OWNER_ORANGE, m_orange_button);
	DDX_Control(pDX, IDC_OWNER_PURPLE, m_purple_button);
	DDX_Control(pDX, IDC_OWNER_TEAL, m_teal_button);

	int button = get_button(m_owner);

	DDX_Radio(pDX, IDC_OWNER_NO_PLAYER, button);
	m_owner = get_player(button);
}

VA(0x00615b90, 0x73)
BOOL t_ownable_owner_pane::OnInitDialog()
{
	CDialog::OnInitDialog();
	if (!m_context.has_players())
	{
		m_no_player_button.EnableWindow(FALSE);
		m_red_button.EnableWindow(FALSE);
		m_blue_button.EnableWindow(FALSE);
		m_green_button.EnableWindow(FALSE);
		m_orange_button.EnableWindow(FALSE);
		m_purple_button.EnableWindow(FALSE);
		m_teal_button.EnableWindow(FALSE);
	}
	return TRUE;
}
