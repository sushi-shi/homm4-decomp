#include "stdafx.h"

#include "edit_random_monster.h"

#include <algorithm>
#include <memory>

#include "abstract_scriptable_army_traits.h"
#include "complex_scriptable_properties_events_page.h"
#include "creature_traits.h"
#include "dialog_template_data.h"
#include "edit_adv_object_context.h"
#include "editor_random_monster.h"
#include "enum_operators.h"
#include "format_string.h"
#include "linked_object_link_pane.h"
#include "mfc_control_item_insert_failure.h"
#include "owned_ptr.h"
#include "patrol_info_pane.h"
#include "random_monster_experience.h"
#include "replace_keywords.h"
#include "resource.h"

// Evidence: the names of the classes stand in the type information. The names of the functions and
// of the members are ours.
namespace
{
	int const k_strength_digits = 9;
	int const k_maximum_strength = 999999999;

	class t_general_page : public CPropertyPage
	{
	public:
		t_general_page(t_editor_random_monster_base& object, t_edit_adv_object_context const& context);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual BOOL OnInitDialog();
		virtual void OnOK();

	private:
		t_editor_random_monster_base&          m_object;
		t_edit_adv_object_context const&       m_context;
		t_dialog_template                      m_dialog_template;
		bool                                   m_modified;
		t_owned_ptr<t_patrol_info_pane>        m_patrol_info_pane;
		t_owned_ptr<t_linked_object_link_pane> m_link_pane;
	}; // SIZE(t_general_page, 0xa4)

	VA(0x0052ffd0, 0x125)
	t_general_page::t_general_page(t_editor_random_monster_base& object, t_edit_adv_object_context const& context)
		: m_object(object), m_context(context), m_modified(false)
	{
		create_dialog_template(IDD_RANDOM_MONSTER_PROPERTIES, "random_monster_properties_general", m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	VA(0x005301a0, 0x11e)
	BOOL t_general_page::OnInitDialog()
	{
		BOOL result = CPropertyPage::OnInitDialog();

		m_patrol_info_pane.reset(new t_patrol_info_pane(this, m_object));
		replace_dlg_item(*this, IDC_PATROL_INFO_PANE, *m_patrol_info_pane);
		m_link_pane.reset(new t_linked_object_link_pane(this, m_object, m_context));
		replace_dlg_item(*this, IDC_LINK_PANE, *m_link_pane);
		return result;
	}

	VA(0x005302c0, 0x36)
	void t_general_page::OnOK()
	{
		CPropertyPage::OnOK();
		if (m_patrol_info_pane->apply())
			m_modified = true;
		if (m_link_pane->apply())
			m_modified = true;
	}

	// How strong the army is: the experience that the game takes for such a monster, or a strength
	// of the map maker's own, which the dialog counts in PEONs, "Peasant Equivalent Opponent
	// Number". In either case the page lists how many creatures of each type that makes.
	class t_strength_page_base : public CPropertyPage
	{
	public:
		t_strength_page_base(t_editor_random_monster_base& object)
			: m_object(object), m_modified(false)
		{
			create_dialog_template(IDD_RANDOM_MONSTER_STRENGTH, "strength_page_base", m_dialog_template);
			m_psp.dwFlags |= PSP_DLGINDIRECT;
			m_psp.pResource = m_dialog_template.get();
		}

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_custom_strength_clicked();
		afx_msg void on_maximum_strength_kill_focus();
		afx_msg void on_minimum_strength_kill_focus();
		DECLARE_MESSAGE_MAP()

		virtual void get_experience_range(int& minimum, int& maximum) const = 0; // without a strength of the map maker's own
		virtual bool is_allowed(t_creature_type type) const = 0;

	private:
		std::string     get_configurations() const;
		t_creature_type get_next_allowed_type(t_creature_type type) const; // starting with type
		void            update_configurations();

		t_dialog_template             m_dialog_template;
		t_editor_random_monster_base& m_object;
		bool                          m_modified;
		bool                          m_is_custom;
		int                           m_minimum; // in peasants; both are 0 without a strength of the map maker's own
		int                           m_maximum;
		CButton                       m_custom_button;
		CEdit                         m_minimum_edit;
		CSpinButtonCtrl               m_minimum_spin;
		CEdit                         m_maximum_edit;
		CSpinButtonCtrl               m_maximum_spin;
		CEdit                         m_configurations_edit;
	}; // SIZE(t_strength_page_base, 0x208)

	BEGIN_MESSAGE_MAP(t_strength_page_base, CPropertyPage)
		ON_BN_CLICKED(IDC_CUSTOM_STRENGTH, on_custom_strength_clicked)
		ON_EN_KILLFOCUS(IDC_MAXIMUM_STRENGTH, on_maximum_strength_kill_focus)
		ON_EN_KILLFOCUS(IDC_MINIMUM_STRENGTH, on_minimum_strength_kill_focus)
	END_MESSAGE_MAP()

	VA(0x00530310, 0x79)
	void t_strength_page_base::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_CUSTOM_STRENGTH, m_custom_button);
		DDX_Control(pDX, IDC_MINIMUM_STRENGTH, m_minimum_edit);
		DDX_Control(pDX, IDC_MINIMUM_STRENGTH_SPIN, m_minimum_spin);
		DDX_Control(pDX, IDC_MAXIMUM_STRENGTH, m_maximum_edit);
		DDX_Control(pDX, IDC_MAXIMUM_STRENGTH_SPIN, m_maximum_spin);
		DDX_Control(pDX, IDC_STRENGTH_CONFIGURATIONS, m_configurations_edit);
	}

	VA(0x00530390, 0x13c)
	BOOL t_strength_page_base::OnInitDialog()
	{
		m_modified = false;
		m_is_custom = m_object.get_minimum_strength() > 0;
		if (m_is_custom)
		{
			m_minimum = m_object.get_minimum_strength();
			m_maximum = m_object.get_maximum_strength();
		}
		else
		{
			m_minimum = 0;
			m_maximum = 0;
		}

		BOOL result = CPropertyPage::OnInitDialog();

		m_custom_button.SetCheck(m_is_custom);
		m_minimum_edit.LimitText(k_strength_digits);
		m_minimum_spin.SetRange(1, UD_MAXVAL);
		m_maximum_edit.LimitText(k_strength_digits);
		m_maximum_spin.SetRange(1, UD_MAXVAL);
		if (m_is_custom)
		{
			set_window_int(m_minimum_edit, m_minimum);
			set_window_int(m_maximum_edit, m_maximum);
		}
		else
		{
			m_minimum_edit.EnableWindow(FALSE);
			m_minimum_spin.EnableWindow(FALSE);
			m_maximum_edit.EnableWindow(FALSE);
			m_maximum_spin.EnableWindow(FALSE);
		}
		update_configurations();
		return result;
	}

	VA(0x005304d0, 0x8d)
	void t_strength_page_base::OnOK()
	{
		CWnd* focus = GetFocus();

		if (focus == &m_minimum_edit || focus == &m_maximum_edit)
			SetFocus(); // the edit's number is taken when it loses the focus
		CPropertyPage::OnOK();
		if (m_is_custom)
		{
			if (m_object.get_minimum_strength() <= 0 || m_minimum != m_object.get_minimum_strength()
			    || m_maximum != m_object.get_maximum_strength())
			{
				m_modified = true;
				m_object.set_strength_range(m_minimum, m_maximum);
			}
		}
		else if (m_object.get_minimum_strength() > 0)
		{
			m_modified = true;
			m_object.set_strength_range(0, 0);
		}
	}

	t_creature_type t_strength_page_base::get_next_allowed_type(t_creature_type type) const
	{
		while (type < k_creature_count && (is_sea_creature(type) || !is_allowed(type)))
			enum_incr(type);
		return type;
	}

	VA(0x00530560, 0x2e0)
	std::string t_strength_page_base::get_configurations() const
	{
		int minimum;
		int maximum;

		if (m_is_custom)
		{
			static int const k_peasant_experience = get_traits(k_creature_peasant).experience;

			minimum = m_minimum * k_peasant_experience;
			maximum = m_maximum * k_peasant_experience;
		}
		else
			get_experience_range(minimum, maximum);

		std::string     result;
		t_creature_type type = get_next_allowed_type(k_creature_air_elemental);

		while (true)
		{
			int experience = get_traits(type).experience;
			int minimum_count = minimum / experience;

			if (minimum_count < 1)
				minimum_count = 1;

			int maximum_count = maximum / experience;

			if (maximum_count < 1)
				maximum_count = 1;
			if (maximum_count != minimum_count)
				result += format_string("%i-%i ", minimum_count, maximum_count);
			else
				result += format_string("%i ", minimum_count);
			result += get_creature_name(type, maximum_count, false, false);
			type = get_next_allowed_type(static_cast<t_creature_type>(type + 1));
			if (type >= k_creature_count)
				break;
			result += "\r\n";
		}
		return result;
	}

	VA(0x00530840, 0xda)
	void t_strength_page_base::on_custom_strength_clicked()
	{
		m_is_custom = !m_is_custom;
		m_custom_button.SetCheck(m_is_custom);
		m_minimum_edit.EnableWindow(m_is_custom);
		m_minimum_spin.EnableWindow(m_is_custom);
		m_maximum_edit.EnableWindow(m_is_custom);
		m_maximum_spin.EnableWindow(m_is_custom);
		if (m_is_custom)
		{
			m_minimum = 1;
			m_maximum = 1;
		}
		else
		{
			m_minimum = 0;
			m_maximum = 0;
		}
		set_window_int(m_minimum_edit, m_minimum);
		set_window_int(m_maximum_edit, m_maximum);
		update_configurations();
	}

	VA(0x00530920, 0x6c)
	void t_strength_page_base::on_maximum_strength_kill_focus()
	{
		limit_window_int(m_maximum_edit, 1, k_maximum_strength);

		int minimum = get_window_int(m_minimum_edit);
		int maximum = get_window_int(m_maximum_edit);

		if (minimum >= maximum)
		{
			minimum = maximum;
			set_window_int(m_minimum_edit, minimum);
		}
		if (minimum != m_minimum || maximum != m_maximum)
		{
			m_minimum = minimum;
			m_maximum = maximum;
			update_configurations();
		}
	}

	VA(0x00530990, 0x6c)
	void t_strength_page_base::on_minimum_strength_kill_focus()
	{
		limit_window_int(m_minimum_edit, 1, k_maximum_strength);

		int minimum = get_window_int(m_minimum_edit);
		int maximum = get_window_int(m_maximum_edit);

		if (minimum >= maximum)
		{
			maximum = minimum;
			set_window_int(m_maximum_edit, maximum);
		}
		if (minimum != m_minimum || maximum != m_maximum)
		{
			m_minimum = minimum;
			m_maximum = maximum;
			update_configurations();
		}
	}

	VA(0x00530a00, 0x7c)
	void t_strength_page_base::update_configurations()
	{
		set_window_text(m_configurations_edit, get_configurations());
	}

	// Of a monster whose level is known.
	class t_random_strength_page : public t_strength_page_base
	{
	public:
		t_random_strength_page(t_editor_random_monster& object);

	protected:
		virtual void get_experience_range(int& minimum, int& maximum) const;
		virtual bool is_allowed(t_creature_type type) const;

	private:
		int m_level;
	}; // SIZE(t_random_strength_page, 0x20c)

	t_random_strength_page::t_random_strength_page(t_editor_random_monster& object)
		: t_strength_page_base(object), m_level(object.get_level())
	{
	}

	VA(0x00530c20, 0x17)
	void t_random_strength_page::get_experience_range(int& minimum, int& maximum) const
	{
		get_random_monster_experience_range(m_level, minimum, maximum);
	}

	VA(0x00530c40, 0x22)
	bool t_random_strength_page::is_allowed(t_creature_type type) const
	{
		return get_traits(type).level == m_level;
	}

	class t_random_random_strength_page : public t_strength_page_base
	{
	public:
		t_random_random_strength_page(t_editor_random_random_monster& object);

	protected:
		virtual void get_experience_range(int& minimum, int& maximum) const;
		virtual bool is_allowed(t_creature_type type) const;
	}; // SIZE(t_random_random_strength_page, 0x208)

	t_random_random_strength_page::t_random_random_strength_page(t_editor_random_random_monster& object)
		: t_strength_page_base(object)
	{
	}

	VA(0x00530d40, 0x16)
	void t_random_random_strength_page::get_experience_range(int& minimum, int& maximum) const
	{
		get_random_monster_experience_range(k_random_monster_level, minimum, maximum);
	}

	// Evidence: folded with an equal function of another class at 0x563d70.
	bool t_random_random_strength_page::is_allowed(t_creature_type type) const
	{
		return true;
	}

	class t_properties_sheet_base : public CPropertySheet
	{
	public:
		t_properties_sheet_base(CWnd* parent, t_editor_random_monster_base& object, t_edit_adv_object_context const& context,
		                        std::auto_ptr<t_strength_page_base> strength_page);
		~t_properties_sheet_base()
		{
			RemovePage(m_events_page.get());
			RemovePage(m_strength_page.get());
			RemovePage(m_general_page.get());
		}

		bool is_modified() const
		{
			return m_general_page->is_modified() || m_strength_page->is_modified() || m_events_page->is_modified();
		}

	private:
		typedef t_complex_scriptable_properties_events_page<t_editor_abstract_scriptable_army> t_events_page;

		t_owned_ptr<t_general_page>       m_general_page;
		t_owned_ptr<t_strength_page_base> m_strength_page;
		t_owned_ptr<t_events_page>        m_events_page;
	}; // SIZE(t_properties_sheet_base, 0x94)

	VA(0x00530d60, 0x293)
	t_properties_sheet_base::t_properties_sheet_base(CWnd* parent, t_editor_random_monster_base& object,
	                                                 t_edit_adv_object_context const&    context,
	                                                 std::auto_ptr<t_strength_page_base> strength_page)
		: CPropertySheet(replace_keywords(k_object_properties_fmt_str, "%type_name", object.get_name()).c_str(), parent),
		  m_general_page(new t_general_page(object, context)), m_strength_page(strength_page),
		  m_events_page(new t_events_page(object, context))
	{
		m_psh.dwFlags |= PSH_NOAPPLYNOW;
		AddPage(m_general_page.get());
		AddPage(m_strength_page.get());
		AddPage(m_events_page.get());
	}

	template <class t_object, class t_strength_page>
	class t_properties_sheet : public t_properties_sheet_base
	{
	public:
		t_properties_sheet(CWnd* parent, t_object& object, t_edit_adv_object_context const& context)
			: t_properties_sheet_base(parent, object, context,
			                          std::auto_ptr<t_strength_page_base>(new t_strength_page(object)))
		{
		}
	};
}

VA(0x005310e0, 0x1b3)
bool edit_random_monster(CWnd* parent, t_editor_random_monster& object, t_edit_adv_object_context const& context)
{
	t_properties_sheet<t_editor_random_monster, t_random_strength_page> sheet(parent, object, context);

	return sheet.DoModal() == IDOK && sheet.is_modified();
}

VA(0x005314e0, 0x19d)
bool edit_random_monster(CWnd* parent, t_editor_random_random_monster& object, t_edit_adv_object_context const& context)
{
	t_properties_sheet<t_editor_random_random_monster, t_random_random_strength_page> sheet(parent, object, context);

	return sheet.DoModal() == IDOK && sheet.is_modified();
}
