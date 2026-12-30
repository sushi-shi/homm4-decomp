#include "stdafx.h"

#include "edit_ownable_event.h"

#include "campaign_editor_strings.h"
#include "discrete_event_properties_sheet.h"
#include "named_event_properties_general_page.h"
#include "ownable_event_properties_general_page.h"
#include "owned_ptr.h"
#include "resource.h"
#include "script_event_properties_general_page.h"
#include "script_event_properties_sheet.h"
#include "timed_event_properties_general_page.h"

// Evidence: the names of the pages and the sheets stand in the type information. The names of the
// members and of the two templates of functions are ours.
namespace
{
	class t_built_in_event_general_page : public t_ownable_event_properties_general_page<t_script_event_properties_general_page>
	{
	public:
		t_built_in_event_general_page(t_event_properties_parent_sheet& sheet, t_editor_ownable_built_in_event& event);
	};

	class t_built_in_event_properties_sheet : public t_discrete_event_properties_sheet
	{
	public:
		t_built_in_event_properties_sheet(CWnd* parent, t_editor_ownable_built_in_event& event, t_script_context script_context,
		                                  t_edit_script_context_info const& context);
		~t_built_in_event_properties_sheet()
		{
			RemovePage(m_general_page.get());
		}

		bool is_modified() const
		{
			return t_discrete_event_properties_sheet::is_modified() || m_general_page->is_modified();
		}

	private:
		t_owned_ptr<t_built_in_event_general_page> m_general_page;
	};

	typedef t_named_event_properties_general_page< t_ownable_event_properties_general_page<t_script_event_properties_general_page> >
		t_ownable_named_event_general_page;

	class t_timed_event_general_page : public t_timed_event_properties_general_page<t_ownable_named_event_general_page>
	{
	public:
		t_timed_event_general_page(t_event_properties_parent_sheet& sheet, t_editor_ownable_timed_event& event);
	};

	class t_timed_event_properties_sheet : public t_discrete_event_properties_sheet
	{
	public:
		t_timed_event_properties_sheet(CWnd* parent, t_editor_ownable_timed_event& event, t_script_context script_context,
		                               t_edit_script_context_info const& context);
		~t_timed_event_properties_sheet()
		{
			RemovePage(m_general_page.get());
		}

		bool is_modified() const
		{
			return t_discrete_event_properties_sheet::is_modified() || m_general_page->is_modified();
		}

	private:
		t_owned_ptr<t_timed_event_general_page> m_general_page;
	};

	class t_triggerable_event_general_page : public t_ownable_named_event_general_page
	{
	public:
		t_triggerable_event_general_page(t_event_properties_parent_sheet& sheet, t_editor_ownable_triggerable_event& event);
	};

	class t_triggerable_event_properties_sheet : public t_discrete_event_properties_sheet
	{
	public:
		t_triggerable_event_properties_sheet(CWnd* parent, t_editor_ownable_triggerable_event& event, t_script_context script_context,
		                                     t_edit_script_context_info const& context);
		~t_triggerable_event_properties_sheet()
		{
			RemovePage(m_general_page.get());
		}

		bool is_modified() const
		{
			return t_discrete_event_properties_sheet::is_modified() || m_general_page->is_modified();
		}

	private:
		t_owned_ptr<t_triggerable_event_general_page> m_general_page;
	};

	class t_continuous_event_general_page : public t_ownable_named_event_general_page
	{
	public:
		t_continuous_event_general_page(t_event_properties_parent_sheet& sheet, t_editor_ownable_continuous_event& event);

		bool is_modified() const
		{
			return t_ownable_named_event_general_page::is_modified() || m_modified;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();

	private:
		t_editor_ownable_continuous_event& m_event;
		bool                               m_modified;
		CButton                            m_run_only_during_owners_turn_button;
	};

	class t_continuous_event_properties_sheet : public t_script_event_properties_sheet
	{
	public:
		t_continuous_event_properties_sheet(CWnd* parent, t_editor_ownable_continuous_event& event, t_script_context script_context,
		                                    t_edit_script_context_info const& context);
		~t_continuous_event_properties_sheet()
		{
			RemovePage(m_general_page.get());
		}

		bool is_modified() const
		{
			return t_script_event_properties_sheet::is_modified() || m_general_page->is_modified();
		}

	private:
		t_owned_ptr<t_continuous_event_general_page> m_general_page;
	};

	template <class t_sheet, class t_event>
	bool edit_event_in_sheet(CWnd* parent, t_event& event, t_script_context script_context,
	                         t_edit_script_context_info const& context)
	{
		t_sheet sheet(parent, event, script_context, context);

		return sheet.DoModal() == IDOK && sheet.is_modified();
	}

	template <class t_sheet, class t_event>
	bool create_event_in_sheet(CWnd* parent, t_event& event, t_script_context script_context,
	                           t_edit_script_context_info const& context)
	{
		t_sheet sheet(parent, event, script_context, context);

		return sheet.DoModal() == IDOK;
	}
}

// Evidence: each page's deleting destructor precedes the first function of its sheet.
// The out-of-line triggerable page constructor also emits bitset<2>::_Tidy at 0x0052aee0.
// LINK drops the constructor itself.
t_built_in_event_general_page::t_built_in_event_general_page(t_event_properties_parent_sheet& sheet,
                                                             t_editor_ownable_built_in_event& event)
	: t_ownable_event_properties_general_page<t_script_event_properties_general_page>(
		  IDD_OWNABLE_BUILT_IN_EVENT, "ownable_built_in_event_properties_general", sheet, event)
{
}

VA(0x00528960, 0x158)
t_built_in_event_properties_sheet::t_built_in_event_properties_sheet(CWnd* parent, t_editor_ownable_built_in_event& event,
                                                                     t_script_context script_context,
                                                                     t_edit_script_context_info const& context)
	: t_discrete_event_properties_sheet(parent, k_built_in_event_type_name_str, event, script_context, context),
	  m_general_page(new t_built_in_event_general_page(*this, event))
{
	AddPage(m_general_page.get());
	add_pages();
}

t_timed_event_general_page::t_timed_event_general_page(t_event_properties_parent_sheet& sheet,
                                                       t_editor_ownable_timed_event& event)
	: t_timed_event_properties_general_page<t_ownable_named_event_general_page>(
		  IDD_OWNABLE_TIMED_EVENT, "ownable_timed_event_properties_general", sheet, event)
{
}

VA(0x00528e30, 0x15f)
t_timed_event_properties_sheet::t_timed_event_properties_sheet(CWnd* parent, t_editor_ownable_timed_event& event,
                                                               t_script_context script_context,
                                                               t_edit_script_context_info const& context)
	: t_discrete_event_properties_sheet(parent, k_timed_event_type_name_str, event, script_context, context),
	  m_general_page(new t_timed_event_general_page(*this, event))
{
	AddPage(m_general_page.get());
	add_pages();
}

t_triggerable_event_general_page::t_triggerable_event_general_page(t_event_properties_parent_sheet& sheet,
                                                                   t_editor_ownable_triggerable_event& event)
	: t_ownable_named_event_general_page(
		  IDD_OWNABLE_TRIGGERABLE_EVENT, "ownable_triggerable_event_properties_general", sheet, event)
{
}

VA(0x00529130, 0x132)
t_triggerable_event_properties_sheet::t_triggerable_event_properties_sheet(CWnd* parent, t_editor_ownable_triggerable_event& event,
                                                                           t_script_context script_context,
                                                                           t_edit_script_context_info const& context)
	: t_discrete_event_properties_sheet(parent, k_triggerable_event_type_name_str, event, script_context, context),
	  m_general_page(new t_triggerable_event_general_page(*this, event))
{
	AddPage(m_general_page.get());
	add_pages();
}

t_continuous_event_general_page::t_continuous_event_general_page(t_event_properties_parent_sheet& sheet,
                                                                 t_editor_ownable_continuous_event& event)
	: t_ownable_named_event_general_page(
		  IDD_OWNABLE_CONTINUOUS_EVENT, "ownable_continuous_event_properties_general", sheet, event),
	  m_event(event), m_modified(false)
{
}

VA(0x00529420, 0x7b)
void t_continuous_event_general_page::DoDataExchange(CDataExchange* pDX)
{
	t_ownable_named_event_general_page::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_RUN_ONLY_DURING_OWNERS_TURN, m_run_only_during_owners_turn_button);
}

VA(0x005294a0, 0x10a)
BOOL t_continuous_event_general_page::OnInitDialog()
{
	m_modified = false;

	BOOL result = t_ownable_named_event_general_page::OnInitDialog();

	m_run_only_during_owners_turn_button.SetCheck(m_event.get_run_only_during_owners_turn());
	return result;
}

VA(0x005295b0, 0x3c)
void t_continuous_event_general_page::OnOK()
{
	t_ownable_named_event_general_page::OnOK();

	bool run_only_during_owners_turn = m_run_only_during_owners_turn_button.GetCheck() != BST_UNCHECKED;
	if (run_only_during_owners_turn != m_event.get_run_only_during_owners_turn())
	{
		m_modified = true;
		m_event.set_run_only_during_owners_turn(run_only_during_owners_turn);
	}
}

VA(0x005295f0, 0x159)
t_continuous_event_properties_sheet::t_continuous_event_properties_sheet(CWnd* parent, t_editor_ownable_continuous_event& event,
                                                                         t_script_context script_context,
                                                                         t_edit_script_context_info const& context)
	: t_script_event_properties_sheet(parent, k_continuous_event_type_name_str, event, script_context, context),
	  m_general_page(new t_continuous_event_general_page(*this, event))
{
	AddPage(m_general_page.get());
	add_pages();
}

VA(0x005297f0, 0x12)
bool edit_event(CWnd* parent, t_editor_ownable_built_in_event& event, t_script_context script_context,
                t_edit_script_context_info const& context)
{
	return edit_event_in_sheet<t_built_in_event_properties_sheet>(parent, event, script_context, context);
}

VA(0x00529810, 0x12)
bool edit_event(CWnd* parent, t_editor_ownable_timed_event& event, t_script_context script_context,
                t_edit_script_context_info const& context)
{
	return edit_event_in_sheet<t_timed_event_properties_sheet>(parent, event, script_context, context);
}

VA(0x00529830, 0x12)
bool create_event(CWnd* parent, t_editor_ownable_timed_event& event, t_script_context script_context,
                  t_edit_script_context_info const& context)
{
	return create_event_in_sheet<t_timed_event_properties_sheet>(parent, event, script_context, context);
}

VA(0x00529850, 0x12)
bool edit_event(CWnd* parent, t_editor_ownable_triggerable_event& event, t_script_context script_context,
                t_edit_script_context_info const& context)
{
	return edit_event_in_sheet<t_triggerable_event_properties_sheet>(parent, event, script_context, context);
}

VA(0x00529870, 0x12)
bool create_event(CWnd* parent, t_editor_ownable_triggerable_event& event, t_script_context script_context,
                  t_edit_script_context_info const& context)
{
	return create_event_in_sheet<t_triggerable_event_properties_sheet>(parent, event, script_context, context);
}

VA(0x00529890, 0x12)
bool edit_event(CWnd* parent, t_editor_ownable_continuous_event& event, t_script_context script_context,
                t_edit_script_context_info const& context)
{
	return edit_event_in_sheet<t_continuous_event_properties_sheet>(parent, event, script_context, context);
}

VA(0x005298b0, 0x12)
bool create_event(CWnd* parent, t_editor_ownable_continuous_event& event, t_script_context script_context,
                  t_edit_script_context_info const& context)
{
	return create_event_in_sheet<t_continuous_event_properties_sheet>(parent, event, script_context, context);
}
