#include "stdafx.h"

#include "edit_garrisoned_adv_object.h"

#include <memory>

#include "army_troops_dialog.h"
#include "campaign_editor_strings.h"
#include "complex_scriptable_properties_events_page.h"
#include "dialog_template_data.h"
#include "edit_adv_object_context.h"
#include "editor_army_troops.h"
#include "editor_ownable_garrisoned_adv_object.h"
#include "editor_player_name.h"
#include "enum_operators.h"
#include "external_string.h"
#include "mfc_control_item_insert_failure.h"
#include "owned_ptr.h"
#include "replace_keywords.h"
#include "resource.h"

// Evidence: the names of the tables are constants of this object, at 0x00737970. The names of the
// members are ours.
template <>
struct t_complex_scriptable_traits<t_editor_garrisoned_adv_object>
{
	enum
	{
		k_events_page_id = IDD_GARRISON_EVENTS,
		k_built_in_event_list_id = IDD_GARRISON_BUILT_IN_EVENT_LIST,
		k_timed_event_list_id = IDD_GARRISON_TIMED_EVENT_LIST,
		k_named_event_list_id = IDD_GARRISON_NAMED_EVENT_LIST,

		k_built_in_event_count = k_garrison_scriptable_event_count
	};

	static char const k_events_page_table_name[];
	static char const k_built_in_event_list_table_name[];
	static char const k_timed_event_list_table_name[];
	static char const k_named_event_list_table_name[];

	static std::string const& get_built_in_event_name(int event)
	{
		static t_external_string const* const k_names[k_built_in_event_count] = {
			&k_garrison_event_begin_combat_str,
			&k_garrison_event_lose_combat_str,
			&k_garrison_event_win_combat_str,
			&k_garrison_event_entered_str,
		};

		return *k_names[event];
	}
	static t_script_context get_script_context() // of the events that are not built in
	{
		return k_script_context_garrison;
	}
};

char const t_complex_scriptable_traits<t_editor_garrisoned_adv_object>::k_events_page_table_name[] = "properties_events";
char const t_complex_scriptable_traits<t_editor_garrisoned_adv_object>::k_built_in_event_list_table_name[] = "built_in_event_list";
char const t_complex_scriptable_traits<t_editor_garrisoned_adv_object>::k_timed_event_list_table_name[] = "event_list";
char const t_complex_scriptable_traits<t_editor_garrisoned_adv_object>::k_named_event_list_table_name[] = "event_list";

// Evidence: the names of the classes stand in the type information. The names of the functions and
// of the members are ours.
namespace
{
	class t_garrison_page_base : public CPropertyPage
	{
	public:
		t_garrison_page_base(t_editor_garrisoned_adv_object& object, t_edit_adv_object_context const& context, UINT id,
		                     std::string const& table_name);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_custom_garrison_clicked();
		DECLARE_MESSAGE_MAP()

		void set_modified()
		{
			m_modified = true;
		}

	private:
		t_edit_adv_object_context const&  m_context;
		CButton                           m_custom_garrison_button;
		t_dialog_template                 m_dialog_template;
		t_owned_ptr<t_army_troops_dialog> m_troops_dialog;
		bool                              m_modified;
		t_editor_garrisoned_adv_object&   m_object;
		t_owned_ptr<t_editor_army_troops> m_garrison; // the one that the dialog changes
	}; // SIZE(t_garrison_page_base, 0xe0)

	BEGIN_MESSAGE_MAP(t_garrison_page_base, CPropertyPage)
		ON_BN_CLICKED(IDC_CUSTOM_GARRISON, on_custom_garrison_clicked)
	END_MESSAGE_MAP()

	VA(0x0051a650, 0xa7)
	t_garrison_page_base::t_garrison_page_base(t_editor_garrisoned_adv_object& object, t_edit_adv_object_context const& context,
	                                           UINT id, std::string const& table_name)
		: m_context(context), m_modified(false), m_object(object)
	{
		create_dialog_template(id, table_name, m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	VA(0x0051a7c0, 0x3c)
	void t_garrison_page_base::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_CUSTOM_GARRISON, m_custom_garrison_button);
		if (pDX->m_bSaveAndValidate && !m_troops_dialog->UpdateData())
			pDX->Fail();
	}

	VA(0x0051a800, 0x14f)
	BOOL t_garrison_page_base::OnInitDialog()
	{
		m_garrison.reset(new t_editor_army_troops(m_object.get_garrison()));
		CPropertyPage::OnInitDialog();
		m_custom_garrison_button.SetCheck(m_object.has_garrison() ? BST_CHECKED : BST_UNCHECKED);
		m_troops_dialog.reset(new t_army_troops_dialog(IDD_GARRISON_TROOPS, this, *m_garrison, m_context, false));
		replace_dlg_item(*this, IDC_PANE, *m_troops_dialog);
		on_custom_garrison_clicked();
		return TRUE;
	}

	VA(0x0051a950, 0x3b)
	void t_garrison_page_base::on_custom_garrison_clicked()
	{
		if (m_custom_garrison_button.GetCheck() != BST_UNCHECKED)
			m_troops_dialog->EnableWindow();
		else
			m_troops_dialog->EnableWindow(FALSE);
	}

	VA(0x0051a990, 0xd2)
	void t_garrison_page_base::OnOK()
	{
		CPropertyPage::OnOK();
		if (m_custom_garrison_button.GetCheck() != BST_UNCHECKED)
		{
			if (!m_object.has_garrison() || !(*m_garrison == m_object.get_garrison()))
			{
				m_modified = true;
				m_object.set_garrison(*m_garrison);
			}
		}
		else if (m_object.has_garrison())
		{
			m_modified = true;
			m_object.remove_garrison();
		}
	}

	class t_garrison_page : public t_garrison_page_base
	{
	public:
		t_garrison_page(t_editor_garrisoned_adv_object& object, t_edit_adv_object_context const& context);
	}; // SIZE(t_garrison_page, 0xe0)

	t_garrison_page::t_garrison_page(t_editor_garrisoned_adv_object& object, t_edit_adv_object_context const& context)
		: t_garrison_page_base(object, context, IDD_GARRISON_PROPERTIES, "garrisoned_properties_garrison")
	{
	}

	class t_ownable_garrison_page : public t_garrison_page_base
	{
	public:
		t_ownable_garrison_page(t_editor_ownable_garrisoned_adv_object& object, t_edit_adv_object_context const& context);

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_owner_changed();
		DECLARE_MESSAGE_MAP()

	private:
		t_player_color get_owner() const
		{
			return static_cast<t_player_color>(m_owner_box.GetItemData(m_owner_box.GetCurSel()));
		}

		CButton                                 m_can_remove_garrison_button; // of a player's own
		CComboBox                               m_owner_box;
		t_editor_ownable_garrisoned_adv_object& m_object;
	}; // SIZE(t_ownable_garrison_page, 0x15c)

	BEGIN_MESSAGE_MAP(t_ownable_garrison_page, t_garrison_page_base)
		ON_CBN_SELCHANGE(IDC_OWNER, on_owner_changed)
	END_MESSAGE_MAP()

	t_ownable_garrison_page::t_ownable_garrison_page(t_editor_ownable_garrisoned_adv_object& object,
	                                                 t_edit_adv_object_context const& context)
		: t_garrison_page_base(object, context, IDD_OWNABLE_GARRISON_PROPERTIES, "ownable_garrisoned_properties_general"),
		  m_object(object)
	{
	}

	VA(0x0051ac20, 0x60)
	void t_ownable_garrison_page::DoDataExchange(CDataExchange* pDX)
	{
		t_garrison_page_base::DoDataExchange(pDX);
		DDX_Control(pDX, IDC_OWNER, m_owner_box);
		DDX_Control(pDX, IDC_CAN_REMOVE_GARRISON, m_can_remove_garrison_button);
	}

	VA(0x0051ac80, 0x15d)
	BOOL t_ownable_garrison_page::OnInitDialog()
	{
		t_garrison_page_base::OnInitDialog();
		insert_item(m_owner_box, get_editor_player_name(k_player_gray), k_player_gray);
		for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
			insert_item(m_owner_box, get_editor_player_name(color), color);
		select_item(m_owner_box, m_object.get_owner());
		m_can_remove_garrison_button.SetCheck(m_object.can_remove_garrison() ? BST_CHECKED : BST_UNCHECKED);
		m_can_remove_garrison_button.EnableWindow(get_owner() != k_player_gray);
		return TRUE;
	}

	VA(0x0051ade0, 0x10d)
	void t_ownable_garrison_page::OnOK()
	{
		t_garrison_page_base::OnOK();

		t_player_color owner = get_owner();

		if (owner != m_object.get_owner())
		{
			set_modified();
			m_object.set_owner(owner);
		}

		bool can_remove_garrison = m_can_remove_garrison_button.GetCheck() != BST_UNCHECKED;

		if (can_remove_garrison != m_object.can_remove_garrison() && owner != k_player_gray)
		{
			set_modified();
			m_object.set_can_remove_garrison(can_remove_garrison);
		}
	}

	VA(0x0051aef0, 0x44)
	void t_ownable_garrison_page::on_owner_changed()
	{
		m_can_remove_garrison_button.EnableWindow(get_owner() != k_player_gray);
	}

	typedef t_complex_scriptable_properties_events_page<t_editor_garrisoned_adv_object> t_events_page;

	class t_garrisoned_adv_object_properties_sheet_base : public CPropertySheet
	{
	public:
		t_garrisoned_adv_object_properties_sheet_base(CWnd* parent, t_editor_garrisoned_adv_object& object,
		                                              t_edit_adv_object_context const& context,
		                                              std::auto_ptr<t_garrison_page_base> garrison_page);
		virtual ~t_garrisoned_adv_object_properties_sheet_base()
		{
			RemovePage(m_garrison_page.get());
			RemovePage(m_events_page.get());
		}

		bool is_modified() const
		{
			return m_garrison_page->is_modified() || m_events_page->is_modified();
		}

	private:
		t_owned_ptr<t_events_page>        m_events_page;
		t_owned_ptr<t_garrison_page_base> m_garrison_page;
	}; // SIZE(t_garrisoned_adv_object_properties_sheet_base, 0x90)

	VA(0x0051af40, 0x25a)
	t_garrisoned_adv_object_properties_sheet_base::t_garrisoned_adv_object_properties_sheet_base(
		CWnd* parent, t_editor_garrisoned_adv_object& object, t_edit_adv_object_context const& context,
		std::auto_ptr<t_garrison_page_base> garrison_page)
		: CPropertySheet(replace_keywords(k_object_properties_fmt_str, "%type_name", object.get_name()).c_str(), parent),
		  m_events_page(new t_events_page(object, context)), m_garrison_page(garrison_page)
	{
		AddPage(m_garrison_page.get());
		AddPage(m_events_page.get());
	}

	class t_garrisoned_adv_object_properties_sheet : public t_garrisoned_adv_object_properties_sheet_base
	{
	public:
		t_garrisoned_adv_object_properties_sheet(CWnd* parent, t_editor_garrisoned_adv_object& object,
		                                         t_edit_adv_object_context const& context);
	}; // SIZE(t_garrisoned_adv_object_properties_sheet, 0x90)


	t_garrisoned_adv_object_properties_sheet::t_garrisoned_adv_object_properties_sheet(
		CWnd* parent, t_editor_garrisoned_adv_object& object, t_edit_adv_object_context const& context)
		: t_garrisoned_adv_object_properties_sheet_base(
			  parent, object, context, std::auto_ptr<t_garrison_page_base>(new t_garrison_page(object, context)))
	{
	}

	class t_ownable_garrisoned_adv_object_properties_sheet : public t_garrisoned_adv_object_properties_sheet_base
	{
	public:
		t_ownable_garrisoned_adv_object_properties_sheet(CWnd* parent, t_editor_ownable_garrisoned_adv_object& object,
		                                                 t_edit_adv_object_context const& context);
	}; // SIZE(t_ownable_garrisoned_adv_object_properties_sheet, 0x90)

	t_ownable_garrisoned_adv_object_properties_sheet::t_ownable_garrisoned_adv_object_properties_sheet(
		CWnd* parent, t_editor_ownable_garrisoned_adv_object& object, t_edit_adv_object_context const& context)
		: t_garrisoned_adv_object_properties_sheet_base(
			  parent, object, context, std::auto_ptr<t_garrison_page_base>(new t_ownable_garrison_page(object, context)))
	{
	}
}

VA(0x0051b3b0, 0x1bc)
bool edit_garrisoned_adv_object(CWnd* parent, t_editor_garrisoned_adv_object& object, t_edit_adv_object_context const& context)
{
	t_garrisoned_adv_object_properties_sheet sheet(parent, object, context);

	return sheet.DoModal() == IDOK && sheet.is_modified();
}

VA(0x0051b570, 0x1e4)
bool edit_garrisoned_adv_object(CWnd* parent, t_editor_ownable_garrisoned_adv_object& object,
                                t_edit_adv_object_context const& context)
{
	t_ownable_garrisoned_adv_object_properties_sheet sheet(parent, object, context);

	return sheet.DoModal() == IDOK && sheet.is_modified();
}
