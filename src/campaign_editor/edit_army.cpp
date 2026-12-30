#include "stdafx.h"

#include "edit_army.h"

#include "abstract_scriptable_army_traits.h"
#include "ai_data_property_page.h"
#include "army_troops_dialog.h"
#include "campaign_editor_strings.h"
#include "complex_scriptable_properties_events_page.h"
#include "dialog_template_data.h"
#include "edit_adv_object_context.h"
#include "editor_army.h"
#include "editor_army_troops.h"
#include "editor_player_name.h"
#include "enum_operators.h"
#include "external_string.h"
#include "handler.h"
#include "mfc_control_item_insert_failure.h"
#include "owned_ptr.h"
#include "patrol_info_pane.h"
#include "resource.h"
#include "town_properties.h"
#include "town_type.h"

// Evidence: the names of the classes stand in the type information. The names of the functions and
// of the members are ours.
namespace
{
	// An army without a stack needs a ship.
	class t_general_page_parent_sheet
	{
	public:
		virtual void disable_ok_button() = 0;
		virtual void enable_ok_button() = 0;

	protected:
		~t_general_page_parent_sheet()
		{
		}
	}; // SIZE(t_general_page_parent_sheet, 0x4)

	int get_stack_count(t_editor_army_troops const& troops)
	{
		int count = 0;

		for (int slot = 0; slot < t_editor_army_troops::k_stack_count; slot++)
			if (troops.get_stack(slot) != NULL)
				count++;
		return count;
	}

	class t_general_page : public CPropertyPage, private t_army_troops_dialog_client
	{
	public:
		t_general_page(t_general_page_parent_sheet& parent_sheet, t_editor_army& object,
		               t_edit_adv_object_context const& context);

		bool is_modified() const
		{
			return m_modified;
		}

		virtual void on_troops_changed(t_army_troops_dialog& dialog, t_editor_army_troops const& troops);

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_ship_alignment_changed();
		DECLARE_MESSAGE_MAP()

	private:
		void init_patrol_info_pane();
		void init_troops_dialog();
		void init_ship_alignment_box();
		void init_owner_box();

		t_general_page_parent_sheet&      m_parent_sheet;
		t_editor_army&                    m_object;
		t_edit_adv_object_context const&  m_context;
		t_dialog_template                 m_dialog_template;
		bool                              m_modified;
		CButton                           m_add_start_creatures_button;
		CComboBox                         m_owner_box;
		t_town_type                       m_boat_type; // k_town_none on land
		CComboBox                         m_ship_alignment_box;
		t_editor_army_troops              m_troops;
		int                               m_stack_count;
		t_owned_ptr<t_army_troops_dialog> m_troops_dialog;
		t_owned_ptr<t_patrol_info_pane>   m_patrol_info_pane;
	}; // SIZE(t_general_page, 0x184)

	BEGIN_MESSAGE_MAP(t_general_page, CPropertyPage)
		ON_CBN_SELCHANGE(IDC_SHIP_ALIGNMENT, on_ship_alignment_changed)
	END_MESSAGE_MAP()

	VA(0x00507070, 0x1ab)
	t_general_page::t_general_page(t_general_page_parent_sheet& parent_sheet, t_editor_army& object,
	                               t_edit_adv_object_context const& context)
		: m_parent_sheet(parent_sheet), m_object(object), m_context(context), m_modified(false)
	{
		create_dialog_template(IDD_ARMY_PROPERTIES, "army_properties_general", m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	VA(0x00507320, 0x43)
	void t_general_page::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_GIVE_STARTING_TROOPS, m_add_start_creatures_button);
		DDX_Control(pDX, IDC_OWNER, m_owner_box);
		DDX_Control(pDX, IDC_SHIP_ALIGNMENT, m_ship_alignment_box);
	}

	// Retail bug: on opening the page, an empty stack list disables OK even on
	// a ship. Changing to a ship with the same empty list enables OK.
	VA(0x00507370, 0xb2)
	BOOL t_general_page::OnInitDialog()
	{
		m_modified = false;
		m_troops = m_object.get_troops();
		m_stack_count = get_stack_count(m_troops);
		m_boat_type = m_object.get_boat_type();
		CPropertyPage::OnInitDialog();
		init_owner_box();
		init_ship_alignment_box();
		init_troops_dialog();
		init_patrol_info_pane();
		if (m_stack_count <= 0)
			m_parent_sheet.disable_ok_button();
		m_add_start_creatures_button.SetCheck(m_object.get_add_start_creatures());
		return TRUE;
	}

	VA(0x00507430, 0x159)
	void t_general_page::OnOK()
	{
		if (!UpdateData() || !m_troops_dialog->UpdateData())
			return;
		t_editor_army_troops const& troops = m_object.get_troops();

		if (!(m_troops == troops))
		{
			m_modified = true;
			m_object.set_troops(m_troops, m_boat_type);
		}
		else if (m_boat_type != m_object.get_boat_type())
		{
			m_modified = true;
			m_object.set_boat_type(m_boat_type);
		}

		t_player_color owner = static_cast<t_player_color>(m_owner_box.GetItemData(m_owner_box.GetCurSel()));

		if (owner != m_object.get_owner())
		{
			m_modified = true;
			m_object.set_owner(owner);
		}
		m_modified = m_patrol_info_pane->apply() || m_modified;

		bool add_start_creatures = m_add_start_creatures_button.GetCheck() != BST_UNCHECKED;

		if (add_start_creatures != m_object.get_add_start_creatures())
		{
			m_modified = true;
			m_object.set_add_start_creatures(add_start_creatures);
		}
		EndDialog(IDOK);
	}

	VA(0x00507590, 0x71)
	void t_general_page::on_ship_alignment_changed()
	{
		t_town_type boat_type = static_cast<t_town_type>(m_ship_alignment_box.GetItemData(m_ship_alignment_box.GetCurSel()));
		bool        had_boat = m_boat_type != k_town_none;

		m_boat_type = boat_type;
		if (m_stack_count == 0)
		{
			if (boat_type != k_town_none)
			{
				if (!had_boat)
					m_parent_sheet.enable_ok_button();
			}
			else if (had_boat)
				m_parent_sheet.disable_ok_button();
		}
	}

	VA(0x00507610, 0x5a)
	void t_general_page::on_troops_changed(t_army_troops_dialog& dialog, t_editor_army_troops const& troops)
	{
		bool was_empty = m_stack_count == 0;

		m_stack_count = get_stack_count(troops);
		if (m_boat_type == k_town_none)
		{
			if (m_stack_count == 0)
			{
				if (!was_empty)
					m_parent_sheet.disable_ok_button();
			}
			else if (was_empty)
				m_parent_sheet.enable_ok_button();
		}
	}

	VA(0x00507670, 0x111)
	void t_general_page::init_owner_box()
	{
		insert_item(m_owner_box, get_editor_player_name(k_player_gray), k_player_gray);
		for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
			insert_item(m_owner_box, get_editor_player_name(color), color);
		select_item(m_owner_box, m_object.get_owner());
		m_owner_box.EnableWindow(m_context.has_players());
	}

	VA(0x00507790, 0x9f)
	void t_general_page::init_patrol_info_pane()
	{
		m_patrol_info_pane.reset(new t_patrol_info_pane(this, m_object));
		replace_dlg_item(*this, IDC_ARMY_PATROL_INFO_PANE, *m_patrol_info_pane);
	}

	VA(0x00507830, 0xc7)
	void t_general_page::init_ship_alignment_box()
	{
		insert_item(m_ship_alignment_box, k_none_str, k_town_none);
		for (t_town_type type = k_town_life; type < k_town_type_count; enum_incr(type))
			insert_item(m_ship_alignment_box, get_alignment_name(type), type);
		select_item(m_ship_alignment_box, m_boat_type);
	}

	VA(0x00507900, 0xa8)
	void t_general_page::init_troops_dialog()
	{
		m_troops_dialog.reset(new t_army_troops_dialog(this, IDD_ARMY_TROOPS, this, m_troops, m_context, false));
		replace_dlg_item(*this, IDC_PANE, *m_troops_dialog);
	}

	typedef t_complex_scriptable_properties_events_page<t_editor_abstract_scriptable_army> t_events_page;

	class t_army_properties_sheet : public CPropertySheet, private t_general_page_parent_sheet
	{
	public:
		t_army_properties_sheet(CWnd* parent, t_editor_army& object, t_edit_adv_object_context const& context);
		virtual ~t_army_properties_sheet();

		bool is_modified() const
		{
			return m_general_page->is_modified() || m_ai_data_page->is_modified() || m_events_page->is_modified();
		}

		virtual void disable_ok_button();
		virtual void enable_ok_button();

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

	private:
		t_owned_ptr<t_general_page>          m_general_page;
		t_owned_ptr<t_events_page>           m_events_page;
		t_owned_ptr<t_ai_data_property_page> m_ai_data_page;
		int                                  m_ok_button_disable_count;
		CButton                              m_ok_button;
	}; // SIZE(t_army_properties_sheet, 0xd8)

	VA(0x005079b0, 0x273)
	t_army_properties_sheet::t_army_properties_sheet(CWnd* parent, t_editor_army& object,
	                                                 t_edit_adv_object_context const& context)
		: CPropertySheet(k_army_properties_str.c_str(), parent), m_general_page(new t_general_page(*this, object, context)),
		  m_events_page(new t_events_page(object, context)),
		  m_ai_data_page(
			  new t_ai_data_property_page(object.get_ai_importance(), bound_handler(object, &t_editor_army::set_ai_importance)))
	{
		m_psh.dwFlags |= PSH_NOAPPLYNOW;
		AddPage(m_general_page.get());
		AddPage(m_events_page.get());
		AddPage(m_ai_data_page.get());
	}

	VA(0x00507d60, 0xe0)
	t_army_properties_sheet::~t_army_properties_sheet()
	{
		RemovePage(m_ai_data_page.get());
		RemovePage(m_events_page.get());
		RemovePage(m_general_page.get());
	}

	VA(0x00507e40, 0x16)
	void t_army_properties_sheet::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDOK, m_ok_button);
	}

	VA(0x00507e60, 0x23)
	BOOL t_army_properties_sheet::OnInitDialog()
	{
		BOOL result = CPropertySheet::OnInitDialog();

		UpdateData(FALSE);
		m_ok_button_disable_count = 0;
		return result;
	}

	VA(0x00507e90, 0x17)
	void t_army_properties_sheet::disable_ok_button()
	{
		if (m_ok_button_disable_count++ == 0)
			m_ok_button.EnableWindow(FALSE);
	}

	VA(0x00507eb0, 0x14)
	void t_army_properties_sheet::enable_ok_button()
	{
		if (--m_ok_button_disable_count == 0)
			m_ok_button.EnableWindow();
	}
}

VA(0x00507ed0, 0xa3)
bool edit_army(CWnd* parent, t_editor_army& object, t_edit_adv_object_context const& context)
{
	t_army_properties_sheet sheet(parent, object, context);

	return sheet.DoModal() == IDOK && sheet.is_modified();
}
