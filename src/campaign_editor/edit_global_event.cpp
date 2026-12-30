#include "stdafx.h"

#include "edit_global_event.h"

#include "campaign_editor_strings.h"
#include "discrete_event_properties_sheet.h"
#include "named_event_properties_general_page.h"
#include "owned_ptr.h"
#include "resource.h"
#include "script_event_properties_general_page.h"
#include "script_event_properties_sheet.h"
#include "timed_event_properties_general_page.h"

// Evidence: the names of the pages and the sheets stand in the type information. The names of the
// members and of the two templates of functions are ours.
namespace
{
	// The buttons, which are the same for both kinds of events.
	class t_player_filtered_event_properties_general_page_base
	{
	protected:
		~t_player_filtered_event_properties_general_page_base()
		{
		}

		// The place of the button with this number, or the count of the buttons.
		static int find_player_button(int id)
		{
			int i;

			for (i = 0; i < k_max_players; i++)
				if (k_player_button_ids[i] == id)
					break;
			return i;
		}
		static int find_player_type_button(int id)
		{
			int i;

			for (i = 0; i < k_event_player_type_count; i++)
				if (k_player_type_button_ids[i] == id)
					break;
			return i;
		}

		static int const k_player_button_ids[k_max_players];
		static int const k_player_type_button_ids[k_event_player_type_count];
	};

	int const t_player_filtered_event_properties_general_page_base::k_player_button_ids[k_max_players] = {
		IDC_RED_PLAYER_CHECKBOX,
		IDC_BLUE_PLAYER_CHECKBOX,
		IDC_GREEN_PLAYER_CHECKBOX,
		IDC_ORANGE_PLAYER_CHECKBOX,
		IDC_PURPLE_PLAYER_CHECKBOX,
		IDC_TEAL_PLAYER_CHECKBOX,
	};

	int const t_player_filtered_event_properties_general_page_base::k_player_type_button_ids[k_event_player_type_count] = {
		IDC_HUMAN_CHECKBOX,
		IDC_COMPUTER_CHECKBOX,
	};

	// The players for whom the event happens.
	template <class t_base>
	class t_player_filtered_event_properties_general_page
		: public t_base,
		  public t_player_filtered_event_properties_general_page_base
	{
	public:
		template <class t_event>
		t_player_filtered_event_properties_general_page(UINT id, char const* table_name, t_event_properties_parent_sheet& sheet,
		                                                t_event& event)
			: t_base(id, table_name, sheet, event), m_event(event), m_modified(false)
		{
		}

		bool is_modified() const;

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam);
		virtual BOOL OnInitDialog();
		virtual void OnOK();

	private:
		void init_player_buttons();
		void init_player_type_buttons();
		void toggle_player(int player);
		void toggle_player_type(int player_type);

		t_editor_global_player_filtered_event&                   m_event;
		bool                                                     m_modified;
		t_editor_global_player_filtered_event::t_player_set      m_players;
		t_editor_global_player_filtered_event::t_player_type_set m_player_types;
		CButton                                                  m_player_buttons[k_max_players];
		CButton                                                  m_player_type_buttons[k_event_player_type_count];
	};

	template <class t_base>
	bool t_player_filtered_event_properties_general_page<t_base>::is_modified() const
	{
		return t_base::is_modified() || m_modified;
	}

	template <class t_base>
	void t_player_filtered_event_properties_general_page<t_base>::DoDataExchange(CDataExchange* pDX)
	{
		int i;

		t_base::DoDataExchange(pDX);
		for (i = 0; i < k_max_players; i++)
			DDX_Control(pDX, k_player_button_ids[i], m_player_buttons[i]);
		for (i = 0; i < k_event_player_type_count; i++)
			DDX_Control(pDX, k_player_type_button_ids[i], m_player_type_buttons[i]);
	}

	template <class t_base>
	BOOL t_player_filtered_event_properties_general_page<t_base>::OnCommand(WPARAM wParam, LPARAM lParam)
	{
		if (lParam != 0 && HIWORD(wParam) == BN_CLICKED)
		{
			int player = find_player_button(LOWORD(wParam));

			if (player < k_max_players)
			{
				toggle_player(player);
				return TRUE;
			}

			int player_type = find_player_type_button(LOWORD(wParam));

			if (player_type < k_event_player_type_count)
			{
				toggle_player_type(player_type);
				return TRUE;
			}
		}
		return t_base::OnCommand(wParam, lParam);
	}

	template <class t_base>
	BOOL t_player_filtered_event_properties_general_page<t_base>::OnInitDialog()
	{
		m_modified = false;
		m_players = m_event.get_players();
		m_player_types = m_event.get_player_types();

		BOOL result = t_base::OnInitDialog();

		init_player_buttons();
		init_player_type_buttons();
		return result;
	}

	template <class t_base>
	void t_player_filtered_event_properties_general_page<t_base>::OnOK()
	{
		t_base::OnOK();
		if (m_players != m_event.get_players())
		{
			m_modified = true;
			m_event.set_players(m_players);
		}
		if (m_player_types != m_event.get_player_types())
		{
			m_modified = true;
			m_event.set_player_types(m_player_types);
		}
	}

	template <class t_base>
	void t_player_filtered_event_properties_general_page<t_base>::init_player_buttons()
	{
		int i;

		for (i = 0; i < k_max_players; i++)
			m_player_buttons[i].SetCheck(m_players[i]);
	}

	template <class t_base>
	void t_player_filtered_event_properties_general_page<t_base>::init_player_type_buttons()
	{
		int i;

		for (i = 0; i < k_event_player_type_count; i++)
			m_player_type_buttons[i].SetCheck(m_player_types[i]);
	}

	// The last button of a group cannot be switched off.
	template <class t_base>
	void t_player_filtered_event_properties_general_page<t_base>::toggle_player(int player)
	{
		m_players.flip(player);
		if (m_players.none())
			m_players.flip(player);
		m_player_buttons[player].SetCheck(m_players[player]);
	}

	template <class t_base>
	void t_player_filtered_event_properties_general_page<t_base>::toggle_player_type(int player_type)
	{
		m_player_types.flip(player_type);
		if (m_player_types.none())
			m_player_types.flip(player_type);
		m_player_type_buttons[player_type].SetCheck(m_player_types[player_type]);
	}

	typedef t_named_event_properties_general_page<t_script_event_properties_general_page> t_named_event_general_page;
	typedef t_timed_event_properties_general_page<t_named_event_general_page>             t_named_timed_event_general_page;

	class t_timed_event_general_page : public t_player_filtered_event_properties_general_page<t_named_timed_event_general_page>
	{
	public:
		t_timed_event_general_page(t_event_properties_parent_sheet& sheet, t_editor_global_timed_event& event);
	};

	class t_timed_event_properties_sheet : public t_discrete_event_properties_sheet
	{
	public:
		t_timed_event_properties_sheet(CWnd* parent, t_editor_global_timed_event& event, t_script_context script_context,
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

	template <class t_event>
	class t_custom_event_general_page : public t_named_event_general_page
	{
	public:
		t_custom_event_general_page(t_event_properties_parent_sheet& sheet, t_event& event);
	};

	template <class t_event>
	t_custom_event_general_page<t_event>::t_custom_event_general_page(t_event_properties_parent_sheet& sheet, t_event& event)
		: t_named_event_general_page(IDD_GLOBAL_CUSTOM_EVENT, "global_custom_event_properties_general", sheet, event)
	{
	}

	class t_triggerable_event_properties_sheet : public t_discrete_event_properties_sheet
	{
	public:
		t_triggerable_event_properties_sheet(CWnd* parent, t_editor_global_triggerable_event& event, t_script_context script_context,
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
		t_owned_ptr< t_custom_event_general_page<t_editor_global_triggerable_event> > m_general_page;
	};

	class t_continuous_event_properties_sheet : public t_script_event_properties_sheet
	{
	public:
		t_continuous_event_properties_sheet(CWnd* parent, t_editor_global_continuous_event& event, t_script_context script_context,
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
		t_owned_ptr< t_custom_event_general_page<t_editor_global_continuous_event> > m_general_page;
	};

	class t_placed_event_general_page : public t_player_filtered_event_properties_general_page<t_named_event_general_page>
	{
	public:
		t_placed_event_general_page(t_event_properties_parent_sheet& sheet, t_editor_global_placed_event& event);
	};

	class t_placed_event_properties_sheet : public t_discrete_event_properties_sheet
	{
	public:
		t_placed_event_properties_sheet(CWnd* parent, t_editor_global_placed_event& event, t_script_context script_context,
		                                t_edit_script_context_info const& context);
		~t_placed_event_properties_sheet()
		{
			RemovePage(m_general_page.get());
		}

		bool is_modified() const
		{
			return t_discrete_event_properties_sheet::is_modified() || m_general_page->is_modified();
		}

	private:
		t_owned_ptr<t_placed_event_general_page> m_general_page;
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

t_timed_event_general_page::t_timed_event_general_page(t_event_properties_parent_sheet& sheet, t_editor_global_timed_event& event)
	: t_player_filtered_event_properties_general_page<t_named_timed_event_general_page>(
		  IDD_GLOBAL_TIMED_EVENT, "global_timed_event_properties_general", sheet, event)
{
}

VA(0x0051e7e0, 0x158)
t_timed_event_properties_sheet::t_timed_event_properties_sheet(CWnd* parent, t_editor_global_timed_event& event,
                                                               t_script_context script_context,
                                                               t_edit_script_context_info const& context)
	: t_discrete_event_properties_sheet(parent, k_timed_event_type_name_str, event, script_context, context),
	  m_general_page(new t_timed_event_general_page(*this, event))
{
	AddPage(m_general_page.get());
	add_pages();
}

VA(0x0051e9e0, 0x132)
t_triggerable_event_properties_sheet::t_triggerable_event_properties_sheet(CWnd* parent, t_editor_global_triggerable_event& event,
                                                                           t_script_context script_context,
                                                                           t_edit_script_context_info const& context)
	: t_discrete_event_properties_sheet(parent, k_triggerable_event_type_name_str, event, script_context, context),
	  m_general_page(new t_custom_event_general_page<t_editor_global_triggerable_event>(*this, event))
{
	AddPage(m_general_page.get());
	add_pages();
}

VA(0x0051ebc0, 0x132)
t_continuous_event_properties_sheet::t_continuous_event_properties_sheet(CWnd* parent, t_editor_global_continuous_event& event,
                                                                         t_script_context script_context,
                                                                         t_edit_script_context_info const& context)
	: t_script_event_properties_sheet(parent, k_continuous_event_type_name_str, event, script_context, context),
	  m_general_page(new t_custom_event_general_page<t_editor_global_continuous_event>(*this, event))
{
	AddPage(m_general_page.get());
	add_pages();
}

t_placed_event_general_page::t_placed_event_general_page(t_event_properties_parent_sheet& sheet, t_editor_global_placed_event& event)
	: t_player_filtered_event_properties_general_page<t_named_event_general_page>(
		  IDD_GLOBAL_PLACED_EVENT, "global_placed_event_properties_general", sheet, event)
{
}

VA(0x0051eea0, 0x158)
t_placed_event_properties_sheet::t_placed_event_properties_sheet(CWnd* parent, t_editor_global_placed_event& event,
                                                                 t_script_context script_context,
                                                                 t_edit_script_context_info const& context)
	: t_discrete_event_properties_sheet(parent, k_placed_event_type_name_str, event, script_context, context),
	  m_general_page(new t_placed_event_general_page(*this, event))
{
	AddPage(m_general_page.get());
	add_pages();
}

VA(0x0051f0a0, 0x12)
bool edit_event(CWnd* parent, t_editor_global_timed_event& event, t_script_context script_context,
                t_edit_script_context_info const& context)
{
	return edit_event_in_sheet<t_timed_event_properties_sheet>(parent, event, script_context, context);
}

VA(0x0051f0c0, 0x12)
bool create_event(CWnd* parent, t_editor_global_timed_event& event, t_script_context script_context,
                  t_edit_script_context_info const& context)
{
	return create_event_in_sheet<t_timed_event_properties_sheet>(parent, event, script_context, context);
}

VA(0x0051f0e0, 0x12)
bool edit_event(CWnd* parent, t_editor_global_triggerable_event& event, t_script_context script_context,
                t_edit_script_context_info const& context)
{
	return edit_event_in_sheet<t_triggerable_event_properties_sheet>(parent, event, script_context, context);
}

VA(0x0051f100, 0x12)
bool create_event(CWnd* parent, t_editor_global_triggerable_event& event, t_script_context script_context,
                  t_edit_script_context_info const& context)
{
	return create_event_in_sheet<t_triggerable_event_properties_sheet>(parent, event, script_context, context);
}

VA(0x0051f120, 0x12)
bool edit_event(CWnd* parent, t_editor_global_continuous_event& event, t_script_context script_context,
                t_edit_script_context_info const& context)
{
	return edit_event_in_sheet<t_continuous_event_properties_sheet>(parent, event, script_context, context);
}

VA(0x0051f140, 0x12)
bool create_event(CWnd* parent, t_editor_global_continuous_event& event, t_script_context script_context,
                  t_edit_script_context_info const& context)
{
	return create_event_in_sheet<t_continuous_event_properties_sheet>(parent, event, script_context, context);
}

VA(0x0051f160, 0x12)
bool edit_event(CWnd* parent, t_editor_global_placed_event& event, t_script_context script_context,
                t_edit_script_context_info const& context)
{
	return edit_event_in_sheet<t_placed_event_properties_sheet>(parent, event, script_context, context);
}

VA(0x0051f180, 0x12)
bool create_event(CWnd* parent, t_editor_global_placed_event& event, t_script_context script_context,
                  t_edit_script_context_info const& context)
{
	return create_event_in_sheet<t_placed_event_properties_sheet>(parent, event, script_context, context);
}
