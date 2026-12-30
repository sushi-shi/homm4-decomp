#include "stdafx.h"

#include "edit_campaign_properties.h"

#include "campaign_editor_strings.h"
#include "convert_newlines.h"
#include "default_heroes.h"
#include "dialog_template_data.h"
#include "enum_operators.h"
#include "enter_string.h"
#include "expansion_version.h"
#include "format_string.h"
#include "handler.h"
#include "hero_class_properties.h"
#include "hero_portrait.h"
#include "installed_expansion.h"
#include "is_blank.h"
#include "listbox_with_delete_handler.h"
#include "mfc_control_item_insert_failure.h"
#include "owned_ptr.h"
#include "player_color.h"
#include "portrait_control.h"
#include "portrait_ids.h"
#include "replace_keywords.h"
#include "resource.h"
#include "string_vector.h"

// Evidence: the names of the classes stand in the type information. The names of the functions and
// of the members are ours.
namespace
{
	int const k_minimum_choice_count = 2;

	class t_name_page : public CPropertyPage
	{
	public:
		t_name_page(std::string& name, std::string& description);

		bool validate(CPropertySheet& sheet); // shows what is wrong

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();

	private:
		std::string&      m_name;
		std::string&      m_description;
		t_dialog_template m_dialog_template;
		CEdit             m_name_edit;
		CEdit             m_description_edit;
	}; // SIZE(t_name_page, 0x110)

	VA(0x00512db0, 0x142)
	t_name_page::t_name_page(std::string& name, std::string& description) : m_name(name), m_description(description)
	{
		create_dialog_template(IDD_CAMPAIGN_PROPERTIES_NAME, "campaign_properties_name", m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	VA(0x00512f90, 0xa1)
	BOOL t_name_page::OnInitDialog()
	{
		BOOL result = CPropertyPage::OnInitDialog();

		set_window_text(m_name_edit, m_name);
		set_window_text(m_description_edit, add_carriage_returns(m_description));
		return result;
	}

	VA(0x00513040, 0x31)
	void t_name_page::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_NAME, m_name_edit);
		DDX_Control(pDX, IDC_CAMPAIGN_DESCRIPTION, m_description_edit);
	}

	VA(0x00513080, 0x153)
	void t_name_page::OnOK()
	{
		CDialog::OnOK();
		get_window_text(m_name_edit).swap(m_name);
		remove_carriage_returns(get_window_text(m_description_edit)).swap(m_description);
	}

	VA(0x005131e0, 0x149)
	bool t_name_page::validate(CPropertySheet& sheet)
	{
		if (m_hWnd == NULL)
			return true;

		std::string name = get_window_text(m_name_edit);

		if (is_blank(name))
		{
			sheet.SetActivePage(this);
			MessageBox(k_error_campaign_no_name_str.c_str(), NULL, MB_ICONERROR);
			m_name_edit.SetFocus();
			return false;
		}
		return true;
	}

	// What the campaign takes from other campaigns and gives to them.
	class t_cross_campaign_carryover_page : public CPropertyPage
	{
	public:
		t_cross_campaign_carryover_page(bool& has_carryin, t_string_vector& carryin_campaigns, bool& has_carryout);

		bool validate(CPropertySheet& sheet) // shows what is wrong
		{
			if (m_hWnd != NULL && m_carryin_button.GetCheck() != BST_UNCHECKED && m_carryin_campaigns.empty())
			{
				sheet.SetActivePage(this);
				MessageBox(k_error_campaign_no_carryin_names_str.c_str(), NULL, MB_ICONERROR);
				m_new_button.SetFocus();
				return false;
			}
			return true;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_carryin_clicked();
		afx_msg void on_edit_clicked();
		afx_msg void on_new_clicked();
		afx_msg void on_remove_clicked();
		afx_msg void on_selection_changed();
		DECLARE_MESSAGE_MAP()

	private:
		void edit_campaign();
		void remove_campaign();
		void update_controls();

		bool&                         m_has_carryin;
		t_string_vector&              m_carryin_campaigns;
		bool&                         m_has_carryout;
		t_dialog_template             m_dialog_template;
		CButton                       m_carryout_button;
		CButton                       m_carryin_button;
		CStatic                       m_carryin_label;
		t_listbox_with_delete_handler m_carryin_list;
		CButton                       m_new_button;
		CButton                       m_edit_button;
		CButton                       m_remove_button;
	}; // SIZE(t_cross_campaign_carryover_page, 0x244)

	BEGIN_MESSAGE_MAP(t_cross_campaign_carryover_page, CPropertyPage)
		ON_BN_CLICKED(IDC_CARRYIN, on_carryin_clicked)
		ON_BN_CLICKED(IDC_NEW_CARRYIN, on_new_clicked)
		ON_BN_CLICKED(IDC_EDIT_CARRYIN, on_edit_clicked)
		ON_BN_CLICKED(IDC_REMOVE_CARRYIN, on_remove_clicked)
		ON_LBN_SELCHANGE(IDC_CARRYIN_CAMPAIGNS, on_selection_changed)
		ON_LBN_SELCANCEL(IDC_CARRYIN_CAMPAIGNS, on_selection_changed)
		ON_LBN_DBLCLK(IDC_CARRYIN_CAMPAIGNS, on_edit_clicked)
	END_MESSAGE_MAP()

	VA(0x00513340, 0x1e8)
	t_cross_campaign_carryover_page::t_cross_campaign_carryover_page(bool& has_carryin, t_string_vector& carryin_campaigns,
	                                                                 bool& has_carryout)
		: m_has_carryin(has_carryin), m_carryin_campaigns(carryin_campaigns), m_has_carryout(has_carryout)
	{
		create_dialog_template(IDD_CAMPAIGN_PROPERTIES_CARRYOVER, "campaign_properties_carryover", m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
		m_carryin_list.set_delete_handler(bound_handler(*this, &t_cross_campaign_carryover_page::on_remove_clicked));
	}

	VA(0x00513640, 0xb6)
	BOOL t_cross_campaign_carryover_page::OnInitDialog()
	{
		BOOL result = CPropertyPage::OnInitDialog();

		m_carryout_button.SetCheck(m_has_carryout);
		m_carryin_button.SetCheck(m_has_carryin);
		if (m_has_carryin)
		{
			t_string_vector::const_iterator campaign;
			int                             position = 0;

			for (campaign = m_carryin_campaigns.begin(); campaign != m_carryin_campaigns.end(); ++campaign)
			{
				int index = m_carryin_list.AddString(campaign->c_str());

				m_carryin_list.SetItemData(index, position);
				position++;
			}
		}
		update_controls();
		return result;
	}

	VA(0x00513700, 0x8b)
	void t_cross_campaign_carryover_page::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_CARRYOUT, m_carryout_button);
		DDX_Control(pDX, IDC_CARRYIN, m_carryin_button);
		DDX_Control(pDX, IDC_CARRYIN_LABEL, m_carryin_label);
		DDX_Control(pDX, IDC_CARRYIN_CAMPAIGNS, m_carryin_list);
		DDX_Control(pDX, IDC_NEW_CARRYIN, m_new_button);
		DDX_Control(pDX, IDC_EDIT_CARRYIN, m_edit_button);
		DDX_Control(pDX, IDC_REMOVE_CARRYIN, m_remove_button);
	}

	VA(0x00513790, 0x112)
	void t_cross_campaign_carryover_page::OnOK()
	{
		CPropertyPage::OnOK();
		m_has_carryin = m_carryin_button.GetCheck() != BST_UNCHECKED;
		if (!m_has_carryin)
			m_carryin_campaigns.clear();
		m_has_carryout = m_carryout_button.GetCheck() != BST_UNCHECKED;
	}

	VA(0x005138b0, 0xce)
	void t_cross_campaign_carryover_page::update_controls()
	{
		if (m_carryin_button.GetCheck() != BST_UNCHECKED)
		{
			m_carryin_label.EnableWindow();
			m_carryin_list.EnableWindow();
			m_new_button.EnableWindow();

			bool has_selection = m_carryin_list.GetCurSel() >= 0;

			m_edit_button.EnableWindow(has_selection);
			m_remove_button.EnableWindow(has_selection);
		}
		else
		{
			m_carryin_label.EnableWindow(FALSE);
			m_carryin_list.EnableWindow(FALSE);
			m_new_button.EnableWindow(FALSE);
			m_edit_button.EnableWindow(FALSE);
			m_remove_button.EnableWindow(FALSE);
		}
	}

	VA(0x00513980, 0x5)
	void t_cross_campaign_carryover_page::on_carryin_clicked()
	{
		update_controls();
	}

	// Evidence: folded with the equal function of on_carryin_clicked at 0x00513980.
	void t_cross_campaign_carryover_page::on_selection_changed()
	{
		update_controls();
	}

	VA(0x00513990, 0x135)
	void t_cross_campaign_carryover_page::on_new_clicked()
	{
		std::string name;

		if (enter_string(this, name, k_new_carryin_title, k_new_carryin_caption, false))
		{
			int position = m_carryin_campaigns.size();

			m_carryin_campaigns.push_back(name);

			int index = m_carryin_list.AddString(name.c_str());

			m_carryin_list.SetItemData(index, position);
			m_carryin_list.SetCurSel(index);
		}
		update_controls();
	}

	VA(0x00513ad0, 0x19a)
	void t_cross_campaign_carryover_page::edit_campaign()
	{
		int index = m_carryin_list.GetCurSel();

		if (index < 0)
			return;

		int         position = m_carryin_list.GetItemData(index);
		std::string name = m_carryin_campaigns[position];

		if (enter_string(this, name, k_edit_carryin_title, k_edit_carryin_caption, false))
		{
			m_carryin_campaigns[position] = name;
			m_carryin_list.DeleteString(index);
			index = m_carryin_list.InsertString(index, name.c_str());
			m_carryin_list.SetItemData(index, position);
			m_carryin_list.SetCurSel(index);
			update_controls();
		}
	}

	VA(0x00513c70, 0x18b)
	void t_cross_campaign_carryover_page::remove_campaign()
	{
		int index = m_carryin_list.GetCurSel();

		if (index < 0)
			return;

		int position = m_carryin_list.GetItemData(index);

		m_carryin_campaigns.erase(m_carryin_campaigns.begin() + position);
		m_carryin_list.DeleteString(index);
		for (int i = 0; i < m_carryin_list.GetCount(); i++)
		{
			if (m_carryin_list.GetItemData(i) > static_cast<DWORD>(position))
				m_carryin_list.SetItemData(i, m_carryin_list.GetItemData(i) - 1);
		}
		if (m_carryin_list.GetCount() > 0)
		{
			if (index >= m_carryin_list.GetCount())
				m_carryin_list.SetCurSel(index - 1);
			else
				m_carryin_list.SetCurSel(index);
		}
		update_controls();
	}

	VA(0x00513e00, 0x5)
	void t_cross_campaign_carryover_page::on_edit_clicked()
	{
		edit_campaign();
	}

	VA(0x00513e10, 0x5)
	void t_cross_campaign_carryover_page::on_remove_clicked()
	{
		remove_campaign();
	}

	// Whether the player of the first map chooses among several positions, each with a portrait.
	// The portrait has a help balloon and a text for the right mouse button: the name of its hero,
	// or two texts of the author's own.
	class t_choose_position_page : public CPropertyPage
	{
	public:
		t_choose_position_page(t_campaign_position_choice& choice);

		bool validate(CPropertySheet& sheet); // shows what is wrong

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_option_clicked();
		afx_msg void on_player_selected();
		afx_msg void on_portrait_group_selected();
		afx_msg void OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
		DECLARE_MESSAGE_MAP()

	private:
		void init_portrait_control();
		void init_hero_class_box();
		void init_player_box();
		void read_position(); // from the choice
		void update_controls();
		void update_portrait();
		void write_position();

		CButton                         m_enable_button;
		t_campaign_position_choice&     m_choice;
		CEdit                           m_text_edit;
		CStatic                         m_text_label;
		CEdit                           m_balloon_help_edit;
		CButton                         m_custom_help_button;
		CEdit                           m_right_click_text_edit;
		t_player_color                  m_color;
		t_dialog_template               m_dialog_template;
		CComboBox                       m_gender_box;
		CButton                         m_human_button;
		CComboBox                       m_hero_class_box;
		CEdit                           m_max_human_positions_edit;
		CStatic                         m_max_human_positions_label;
		CSpinButtonCtrl                 m_max_human_positions_spin;
		CComboBox                       m_player_box;
		CStatic                         m_player_label;
		t_owned_ptr<t_portrait_control> m_portrait_control;
		CSpinButtonCtrl                 m_portrait_spin;
		int                             m_portrait_index; // among those of the class and the gender
		CStatic                         m_portrait_label;
	}; // SIZE(t_choose_position_page, 0x460)

	BEGIN_MESSAGE_MAP(t_choose_position_page, CPropertyPage)
		ON_BN_CLICKED(IDC_ENABLE_POSITION_CHOICE, on_option_clicked)
		ON_BN_CLICKED(IDC_HUMAN_CHECKBOX, on_option_clicked)
		ON_BN_CLICKED(IDC_CUSTOMIZE_HELP_STRINGS, on_option_clicked)
		ON_CBN_SELCHANGE(IDC_CHOICE_PLAYER, on_player_selected)
		ON_CBN_SELCHANGE(IDC_HERO_CLASS, on_portrait_group_selected)
		ON_CBN_SELCHANGE(IDC_GENDER, on_portrait_group_selected)
		ON_WM_VSCROLL()
	END_MESSAGE_MAP()

	VA(0x00513e30, 0x270)
	t_choose_position_page::t_choose_position_page(t_campaign_position_choice& choice) : m_choice(choice)
	{
		create_dialog_template(IDD_CAMPAIGN_PROPERTIES_CHOOSE_POSITION, "campaign_properties_choose_position", m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	VA(0x00514230, 0x12d)
	void t_choose_position_page::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_ENABLE_POSITION_CHOICE, m_enable_button);
		DDX_Control(pDX, IDC_CHOICE_TEXT_LABEL, m_text_label);
		DDX_Control(pDX, IDC_CHOICE_TEXT, m_text_edit);
		DDX_Control(pDX, IDC_MAX_HUMAN_POSITIONS_LABEL, m_max_human_positions_label);
		DDX_Control(pDX, IDC_MAX_HUMAN_POSITIONS, m_max_human_positions_edit);
		DDX_Control(pDX, IDC_MAX_HUMAN_POSITIONS_SPIN, m_max_human_positions_spin);
		DDX_Control(pDX, IDC_CHOICE_PLAYER_LABEL, m_player_label);
		DDX_Control(pDX, IDC_CHOICE_PLAYER, m_player_box);
		DDX_Control(pDX, IDC_HUMAN_CHECKBOX, m_human_button);
		DDX_Control(pDX, IDC_CHOICE_PORTRAIT_LABEL, m_portrait_label);
		DDX_Control(pDX, IDC_HERO_CLASS, m_hero_class_box);
		DDX_Control(pDX, IDC_GENDER, m_gender_box);
		DDX_Control(pDX, IDC_PORTRAIT_SPIN, m_portrait_spin);
		DDX_Control(pDX, IDC_CUSTOMIZE_HELP_STRINGS, m_custom_help_button);
		DDX_Control(pDX, IDC_BALLOON_HELP, m_balloon_help_edit);
		DDX_Control(pDX, IDC_RIGHT_CLICK_TEXT, m_right_click_text_edit);
	}

	VA(0x00514360, 0x203)
	void t_choose_position_page::write_position()
	{
		bool is_enabled = m_human_button.GetCheck() != BST_UNCHECKED;

		m_choice.set_enabled(m_color, is_enabled);
		if (is_enabled)
		{
			t_hero_class            hero_class = static_cast<t_hero_class>(m_hero_class_box.GetItemData(m_hero_class_box.GetCurSel()));
			bool                    is_male = m_gender_box.GetItemData(m_gender_box.GetCurSel()) == TRUE;
			std::vector<int> const& portrait_ids = get_portrait_ids(hero_class, is_male);

			if (m_portrait_index >= 0 && m_portrait_index < portrait_ids.size())
				m_choice.set_portrait(m_color, portrait_ids[m_portrait_index]);
			else
				m_choice.set_portrait(m_color, k_no_portrait);
			if (m_custom_help_button.GetCheck() != BST_UNCHECKED)
				m_choice.set_custom_help(m_color, get_window_text(m_balloon_help_edit), get_window_text(m_right_click_text_edit));
			else
				m_choice.clear_custom_help(m_color);
		}
		else
		{
			m_choice.set_portrait(m_color, k_no_portrait);
			m_choice.clear_custom_help(m_color);
		}
	}

	VA(0x00514570, 0x1ca)
	void t_choose_position_page::update_controls()
	{
		bool is_choice_enabled = m_enable_button.GetCheck() != BST_UNCHECKED;
		bool is_position_enabled = m_human_button.GetCheck() != BST_UNCHECKED;
		bool has_custom_help = m_custom_help_button.GetCheck() != BST_UNCHECKED;

		m_text_edit.EnableWindow(is_choice_enabled);
		m_text_label.EnableWindow(is_choice_enabled);
		m_player_label.EnableWindow(is_choice_enabled);
		m_player_box.EnableWindow(is_choice_enabled);
		m_human_button.EnableWindow(is_choice_enabled);
		m_max_human_positions_edit.EnableWindow(is_choice_enabled);
		m_max_human_positions_label.EnableWindow(is_choice_enabled);
		m_max_human_positions_spin.EnableWindow(is_choice_enabled);
		m_portrait_label.EnableWindow(is_choice_enabled && is_position_enabled);
		m_hero_class_box.EnableWindow(is_choice_enabled && is_position_enabled);
		m_gender_box.EnableWindow(is_choice_enabled && is_position_enabled);
		m_portrait_spin.EnableWindow(is_choice_enabled && is_position_enabled);
		m_custom_help_button.EnableWindow(is_choice_enabled && is_position_enabled);
		m_balloon_help_edit.EnableWindow(is_choice_enabled && is_position_enabled && has_custom_help);
		m_right_click_text_edit.EnableWindow(is_choice_enabled && is_position_enabled && has_custom_help);
		update_portrait();
	}

	VA(0x00514740, 0x5)
	void t_choose_position_page::on_option_clicked()
	{
		update_controls();
	}

	VA(0x00514750, 0x11)
	void t_choose_position_page::on_player_selected()
	{
		write_position();
		read_position();
	}

	VA(0x00514770, 0x5)
	void t_choose_position_page::on_portrait_group_selected()
	{
		update_portrait();
	}

	VA(0x00514780, 0x10c)
	BOOL t_choose_position_page::OnInitDialog()
	{
		CPropertyPage::OnInitDialog();
		m_enable_button.SetCheck(m_choice.is_enabled());
		set_window_text(m_text_edit, m_choice.get_text());
		set_window_int(m_max_human_positions_edit, m_choice.get_max_human_positions());
		init_portrait_control();
		init_hero_class_box();
		insert_item(m_gender_box, k_male_str, TRUE);
		insert_item(m_gender_box, k_female_str, FALSE);
		m_gender_box.SetCurSel(0);
		init_player_box();
		read_position();
		update_controls();
		m_max_human_positions_spin.SetRange(1, k_max_players);
		m_max_human_positions_spin.SetPos(m_choice.get_max_human_positions());
		return TRUE;
	}

	VA(0x00514890, 0xcf)
	void t_choose_position_page::OnOK()
	{
		CPropertyPage::OnOK();
		write_position();
		m_choice.set_enabled(m_enable_button.GetCheck() != BST_UNCHECKED);
		m_choice.set_text(get_window_text(m_text_edit));
		m_choice.set_max_human_positions(get_window_int(m_max_human_positions_edit));
	}

	VA(0x00514960, 0x25)
	void t_choose_position_page::OnVScroll(UINT, UINT nPos, CScrollBar* pScrollBar)
	{
		if (pScrollBar->GetSafeHwnd() == m_portrait_spin.m_hWnd)
		{
			m_portrait_index = nPos;
			update_portrait();
		}
	}

	VA(0x00514990, 0x1e2)
	void t_choose_position_page::read_position()
	{
		t_player_color color = static_cast<t_player_color>(m_player_box.GetItemData(m_player_box.GetCurSel()));

		m_color = color;
		m_human_button.SetCheck(m_choice.is_enabled(color));

		bool is_portrait_missing = true;

		m_custom_help_button.SetCheck(BST_UNCHECKED);
		if (m_choice.is_enabled(color))
		{
			int portrait_id = m_choice.get_portrait(color);

			if (portrait_id >= 0)
			{
				int biography_id = get_default_biography_id_from_portrait_id(portrait_id);

				if (biography_id >= 0)
				{
					t_hero_class hero_class = get_default_hero_class(biography_id);
					bool         is_male = get_default_is_male(biography_id);

					if (hero_class != k_hero_class_none)
					{
						select_item(m_hero_class_box, hero_class);
						select_item(m_gender_box, is_male ? TRUE : FALSE);

						std::vector<int> const& portrait_ids = get_portrait_ids(hero_class, is_male);

						for (m_portrait_index = 0; m_portrait_index < portrait_ids.size(); m_portrait_index++)
						{
							if (portrait_ids[m_portrait_index] == portrait_id)
							{
								is_portrait_missing = false;
								break;
							}
						}
					}
				}
			}
			if (m_choice.has_custom_help(color))
			{
				m_custom_help_button.SetCheck(BST_CHECKED);
				m_balloon_help_edit.SetWindowText(m_choice.get_help_balloon_text(color).c_str());
				m_right_click_text_edit.SetWindowText(m_choice.get_right_click_text(color).c_str());
			}
		}
		if (is_portrait_missing)
		{
			m_gender_box.SetCurSel(0);
			m_hero_class_box.SetCurSel(0);
			m_portrait_index = 0;
		}
		update_portrait();
		update_controls();
	}

	VA(0x00514b80, 0x2de)
	void t_choose_position_page::update_portrait()
	{
		if (m_enable_button.GetCheck() != BST_UNCHECKED && m_human_button.GetCheck() != BST_UNCHECKED)
		{
			t_hero_class            hero_class = static_cast<t_hero_class>(m_hero_class_box.GetItemData(m_hero_class_box.GetCurSel()));
			bool                    is_male = m_gender_box.GetItemData(m_gender_box.GetCurSel()) == TRUE;
			std::vector<int> const& portrait_ids = get_portrait_ids(hero_class, is_male);

			if (m_portrait_index < 0)
				m_portrait_index = 0;
			else if (m_portrait_index >= portrait_ids.size())
				m_portrait_index = portrait_ids.size() - 1;

			int portrait_id = portrait_ids[m_portrait_index];

			m_portrait_control->set_portrait(get_hero_portrait(portrait_id, t_portrait_control::k_portrait_size.y));
			m_portrait_spin.SetRange(0, portrait_ids.size() - 1);
			m_portrait_spin.SetPos(m_portrait_index);
			if (m_custom_help_button.GetCheck() == BST_UNCHECKED)
			{
				std::string name;
				int         biography_id = get_default_biography_id_from_portrait_id(portrait_id);

				if (biography_id >= 0)
					name = get_default_name(biography_id);
				// Both texts are the hero's name then, as in the dialog of the game.
				m_balloon_help_edit.SetWindowText(name.c_str());
				m_right_click_text_edit.SetWindowText(name.c_str());
			}
		}
		else
		{
			m_portrait_control->set_portrait(t_cached_ptr<t_bitmap_layer>());
			m_custom_help_button.SetCheck(BST_UNCHECKED);
			m_balloon_help_edit.SetWindowText("");
			m_right_click_text_edit.SetWindowText("");
		}
	}

	VA(0x00514e60, 0xab)
	void t_choose_position_page::init_hero_class_box()
	{
		for (t_hero_class hero_class = k_hero_class_knight; hero_class < k_hero_class_basic_count; enum_incr(hero_class))
			insert_item(m_hero_class_box, get_class_name(hero_class), hero_class);
		m_hero_class_box.SetCurSel(0);
	}

	VA(0x00514f10, 0xab)
	void t_choose_position_page::init_player_box()
	{
		for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
			insert_item(m_player_box, get_player_color_name(color), color);
		m_player_box.SetCurSel(0);
	}

	VA(0x00514fc0, 0xf6)
	void t_choose_position_page::init_portrait_control()
	{
		CWnd* placeholder = GetDlgItem(IDC_PORTRAIT);
		CRect rect;

		placeholder->GetWindowRect(&rect);
		ScreenToClient(&rect);
		m_portrait_control.reset(new t_portrait_control(this));
		m_portrait_control->SetWindowPos(placeholder, rect.left, rect.top, rect.Width(), rect.Height(), 0);
		placeholder->DestroyWindow();

		UDACCEL acceleration;

		// The portraits always change one by one.
		m_portrait_spin.GetAccel(1, &acceleration);
		m_portrait_spin.SetAccel(1, &acceleration);
	}

	VA(0x005150c0, 0x36e)
	bool t_choose_position_page::validate(CPropertySheet& sheet)
	{
		if (m_hWnd == NULL || m_enable_button.GetCheck() == BST_UNCHECKED)
			return true;

		std::string text = get_window_text(m_text_edit);

		if (is_blank(text))
		{
			sheet.SetActivePage(this);
			MessageBox(k_error_campaign_no_choice_text_str.c_str(), NULL, MB_ICONERROR);
			m_text_edit.SetFocus();
			return false;
		}

		int max_human_positions = get_window_int(m_max_human_positions_edit);

		if (max_human_positions < 1 || max_human_positions > k_max_players)
		{
			sheet.SetActivePage(this);

			std::string message = replace_keywords(k_error_campaign_max_human_positions_range_str, "%max",
			                                       format_string("%d", k_max_players));

			MessageBox(message.c_str(), NULL, MB_ICONERROR);
			m_max_human_positions_edit.SetFocus();
			return false;
		}
		write_position();

		int count = 0;

		for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
		{
			if (m_choice.is_enabled(color))
			{
				count++;
				if (m_choice.get_portrait(color) < 0)
				{
					sheet.SetActivePage(this);
					select_item(m_player_box, color);
					MessageBox(k_error_campaign_no_choice_portrait_str.c_str(), NULL, MB_ICONERROR);
					m_portrait_spin.SetFocus();
					return false;
				}
			}
		}
		if (count < k_minimum_choice_count)
		{
			sheet.SetActivePage(this);
			MessageBox(k_error_campaign_not_enough_choices_str.c_str(), NULL, MB_ICONERROR);
			m_player_box.SetFocus();
			return false;
		}
		if (count < max_human_positions)
		{
			sheet.SetActivePage(this);
			MessageBox(k_error_campaign_max_less_than_choices_str.c_str(), NULL, MB_ICONERROR);
			m_player_box.SetFocus();
			return false;
		}
		return true;
	}

	class t_campaign_properties_sheet : public CPropertySheet
	{
	public:
		t_campaign_properties_sheet(CWnd* parent, std::string& name, std::string& description, bool& has_carryin,
		                            t_string_vector& carryin_campaigns, bool& has_carryout, t_campaign_position_choice& choice);
		~t_campaign_properties_sheet()
		{
		}

		virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam);
		virtual BOOL OnInitDialog();

	private:
		t_owned_ptr<t_name_page>                     m_name_page;
		t_owned_ptr<t_cross_campaign_carryover_page> m_carryover_page;
		t_owned_ptr<t_choose_position_page>          m_choose_position_page; // only with the second expansion
	}; // SIZE(t_campaign_properties_sheet, 0x94)

	VA(0x00515430, 0x179)
	t_campaign_properties_sheet::t_campaign_properties_sheet(CWnd* parent, std::string& name, std::string& description,
	                                                         bool& has_carryin, t_string_vector& carryin_campaigns,
	                                                         bool& has_carryout, t_campaign_position_choice& choice)
		: CPropertySheet(k_campaign_properties_title.c_str(), parent), m_name_page(new t_name_page(name, description)),
		  m_carryover_page(new t_cross_campaign_carryover_page(has_carryin, carryin_campaigns, has_carryout))
	{
		if (get_installed_expansion() >= k_winds_of_war)
			m_choose_position_page.reset(new t_choose_position_page(choice));
		m_psh.dwFlags |= PSH_NOAPPLYNOW;
		AddPage(m_name_page.get());
		AddPage(m_carryover_page.get());
		if (m_choose_position_page.get() != NULL)
			AddPage(m_choose_position_page.get());
	}

	VA(0x00515660, 0x19)
	BOOL t_campaign_properties_sheet::OnInitDialog()
	{
		BOOL result = CPropertySheet::OnInitDialog();

		UpdateData(FALSE);
		return result;
	}

	VA(0x00515680, 0xf0)
	BOOL t_campaign_properties_sheet::OnCommand(WPARAM wParam, LPARAM lParam)
	{
		if (LOWORD(wParam) == IDOK && HIWORD(wParam) == BN_CLICKED)
		{
			if (!m_name_page->validate(*this) || !m_carryover_page->validate(*this)
			    || (m_choose_position_page.get() != NULL && !m_choose_position_page->validate(*this)))
				return TRUE;
		}
		return CPropertySheet::OnCommand(wParam, lParam);
	}
}

VA(0x00515770, 0xf0)
bool edit_campaign_properties(CWnd* parent, std::string& name, std::string& description, bool& has_carryin,
                              t_string_vector& carryin_campaigns, bool& has_carryout, t_campaign_position_choice& choice)
{
	t_campaign_properties_sheet sheet(parent, name, description, has_carryin, carryin_campaigns, has_carryout, choice);

	return sheet.DoModal() == IDOK;
}
