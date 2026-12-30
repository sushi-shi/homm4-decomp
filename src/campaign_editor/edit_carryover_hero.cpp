#include "stdafx.h"

#include "edit_carryover_hero.h"

#include "abstract_scriptable_hero_traits.h"
#include "campaign_editor_strings.h"
#include "complex_scriptable_properties_events_page.h"
#include "dialog_template_data.h"
#include "edit_adv_object_context.h"
#include "editor_carryover_hero.h"
#include "editor_player_name.h"
#include "enum_operators.h"
#include "external_string.h"
#include "is_blank.h"
#include "mfc_control_item_insert_failure.h"
#include "owned_ptr.h"
#include "patrol_info_pane.h"
#include "replace_keywords.h"
#include "resource.h"

namespace
{
	// The sheet cannot be closed with OK while a certain hero is asked for and has no name.
	class t_general_page_client
	{
	public:
		virtual void disable_ok_button() = 0;
		virtual void enable_ok_button() = 0;

	protected:
		~t_general_page_client()
		{
		}
	};

	class t_general_page : public CPropertyPage
	{
	public:
		t_general_page(t_general_page_client& client, t_editor_carryover_hero& object,
		               t_edit_adv_object_context const& context);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_hero_name_edited();
		afx_msg void on_hero_name_selected();
		afx_msg void on_hero_type_clicked();
		DECLARE_MESSAGE_MAP()

	private:
		void apply_owner();
		void init_hero_name_box();
		void init_hero_controls();
		void on_hero_name_changed(std::string const& name)
		{
			if (!is_blank(name))
			{
				if (!m_has_valid_name)
				{
					m_client.enable_ok_button();
					m_has_valid_name = true;
				}
			}
			else if (m_has_valid_name)
			{
				m_client.disable_ok_button();
				m_has_valid_name = false;
			}
		}

		t_general_page_client&           m_client;
		t_editor_carryover_hero&         m_object;
		t_edit_adv_object_context const& m_context;
		t_dialog_template                m_dialog_template;
		bool                             m_modified;
		bool                             m_specific_hero; // false: the most powerful one that is left
		bool                             m_has_valid_name;
		CComboBox                        m_owner_box;
		CButton                          m_any_hero_button;
		CButton                          m_specific_hero_button;
		CComboBox                        m_hero_name_box;
		t_owned_ptr<t_patrol_info_pane>  m_patrol_info_pane;
	};

	BEGIN_MESSAGE_MAP(t_general_page, CPropertyPage)
		ON_CBN_EDITCHANGE(IDC_HERO_NAME, on_hero_name_edited)
		ON_CBN_SELCHANGE(IDC_HERO_NAME, on_hero_name_selected)
		ON_BN_CLICKED(IDC_ANY_HERO, on_hero_type_clicked)
		ON_BN_CLICKED(IDC_SPECIFIC_HERO, on_hero_type_clicked)
	END_MESSAGE_MAP()

	t_general_page::t_general_page(t_general_page_client& client, t_editor_carryover_hero& object,
	                               t_edit_adv_object_context const& context)
		: m_client(client), m_object(object), m_context(context), m_modified(false)
	{
		create_dialog_template(IDD_CARRYOVER_HERO_PROPERTIES, "carryover_hero_properties_general", m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	void t_general_page::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_OWNER, m_owner_box);
		DDX_Control(pDX, IDC_ANY_HERO, m_any_hero_button);
		DDX_Control(pDX, IDC_SPECIFIC_HERO, m_specific_hero_button);
		DDX_Control(pDX, IDC_HERO_NAME, m_hero_name_box);
	}

	BOOL t_general_page::OnInitDialog()
	{
		m_modified = false;
		m_has_valid_name = true;
		m_specific_hero = !m_object.get_hero_name().empty();

		BOOL result = CPropertyPage::OnInitDialog();

		insert_item(m_owner_box, get_editor_player_name(k_player_gray), k_player_gray);
		for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
			insert_item(m_owner_box, get_editor_player_name(color), color);
		select_item(m_owner_box, m_object.get_owner());
		m_owner_box.EnableWindow(m_context.has_players());
		init_hero_controls();
		m_patrol_info_pane.reset(new t_patrol_info_pane(this, m_object));
		replace_dlg_item(*this, IDC_PATROL_INFO_PANE, *m_patrol_info_pane);
		return result;
	}

	void t_general_page::init_hero_controls()
	{
		(m_specific_hero ? m_specific_hero_button : m_any_hero_button).SetCheck(BST_CHECKED);
		init_hero_name_box();
		if (m_specific_hero)
			set_window_text(m_hero_name_box, m_object.get_hero_name());
		else
			m_hero_name_box.EnableWindow(FALSE);
	}

	void t_general_page::init_hero_name_box()
	{
		t_editor_name_set const&                names = m_context.get_campaign_hero_names();
		t_editor_name_set::const_iterator const end = names.end();

		for (t_editor_name_set::const_iterator name = names.begin(); name != end; ++name)
			insert_item(m_hero_name_box, *name, 0);
	}

	void t_general_page::OnOK()
	{
		CPropertyPage::OnOK();
		apply_owner();

		std::string hero_name;

		if (m_specific_hero)
			hero_name = get_window_text(m_hero_name_box);
		if (hero_name != m_object.get_hero_name())
		{
			m_modified = true;
			m_object.set_hero_name(hero_name);
		}
		if (m_patrol_info_pane->apply())
			m_modified = true;
	}

	void t_general_page::apply_owner()
	{
		t_player_color owner = static_cast<t_player_color>(m_owner_box.GetItemData(m_owner_box.GetCurSel()));

		if (owner != m_object.get_owner())
		{
			m_modified = true;
			m_object.set_owner(owner);
		}
	}

	void t_general_page::on_hero_name_edited()
	{
		on_hero_name_changed(get_window_text(m_hero_name_box));
	}

	void t_general_page::on_hero_name_selected()
	{
		int index = m_hero_name_box.GetCurSel();

		on_hero_name_changed(index >= 0 ? get_item_text(m_hero_name_box, index) : std::string());
	}

	void t_general_page::on_hero_type_clicked()
	{
		if (m_specific_hero_button.GetCheck() != BST_UNCHECKED)
		{
			if (!m_specific_hero)
			{
				m_hero_name_box.EnableWindow();
				m_has_valid_name = false;
				m_client.disable_ok_button();
				m_specific_hero = true;
			}
		}
		else if (m_specific_hero)
		{
			set_window_text(m_hero_name_box, std::string());
			m_hero_name_box.EnableWindow(FALSE);
			if (!m_has_valid_name)
				m_client.enable_ok_button();
			m_specific_hero = false;
		}
	}

	typedef t_complex_scriptable_properties_events_page<t_editor_abstract_scriptable_hero> t_events_page;

	class t_properties_sheet : public CPropertySheet, private t_general_page_client
	{
	public:
		t_properties_sheet(CWnd* parent, t_editor_carryover_hero& object, t_edit_adv_object_context const& context);

		bool is_modified() const
		{
			return m_general_page->is_modified() || m_events_page->is_modified();
		}

		virtual void disable_ok_button();
		virtual void enable_ok_button();

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

	private:
		t_owned_ptr<t_general_page> m_general_page;
		t_owned_ptr<t_events_page>  m_events_page;
		CButton                     m_ok_button;
		int                         m_ok_button_disable_count;
	};

	t_properties_sheet::t_properties_sheet(CWnd* parent, t_editor_carryover_hero& object,
	                                       t_edit_adv_object_context const& context)
		: CPropertySheet(replace_keywords(k_object_properties_fmt_str, "%type_name", object.get_name()).c_str(), parent),
		  m_general_page(new t_general_page(*this, object, context)), m_events_page(new t_events_page(object, context))
	{
		m_psh.dwFlags |= PSH_NOAPPLYNOW;
		AddPage(m_general_page.get());
		AddPage(m_events_page.get());
	}

	void t_properties_sheet::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDOK, m_ok_button);
	}

	BOOL t_properties_sheet::OnInitDialog()
	{
		BOOL result = CPropertySheet::OnInitDialog();

		UpdateData(FALSE);
		m_ok_button_disable_count = 0;
		return result;
	}

	void t_properties_sheet::disable_ok_button()
	{
		if (m_ok_button_disable_count++ == 0)
			m_ok_button.EnableWindow(FALSE);
	}

	void t_properties_sheet::enable_ok_button()
	{
		if (--m_ok_button_disable_count == 0)
			m_ok_button.EnableWindow();
	}
}

bool edit_carryover_hero(CWnd* parent, t_editor_carryover_hero& object, t_edit_adv_object_context const& context)
{
	t_properties_sheet sheet(parent, object, context);

	return sheet.DoModal() == IDOK && sheet.is_modified();
}
