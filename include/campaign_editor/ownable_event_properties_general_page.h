// The owners on the first page of an event's sheet: the event happens only for them.
//
// Evidence: the template and its second base are in the type information. The names of the members
// and of the file are ours; in the alphabet of the linked objects the file stands where a file of
// this name would.
#ifndef OWNABLE_EVENT_PROPERTIES_GENERAL_PAGE_H
#define OWNABLE_EVENT_PROPERTIES_GENERAL_PAGE_H

#include "editor_ownable_event.h"
#include "script_event_properties_sheet.h"

// The buttons, which are the same for all kinds of events.
class t_ownable_event_properties_general_page_base
{
protected:
	~t_ownable_event_properties_general_page_base()
	{
	}

	// The place of the button with this number, or the count of the buttons.
	static int find_player_button(int id);
	static int find_player_type_button(int id);

	static int const k_player_button_ids[k_player_color_count];
	static int const k_player_type_button_ids[k_event_player_type_count];
};

template <class t_base>
class t_ownable_event_properties_general_page : public t_base, public t_ownable_event_properties_general_page_base
{
public:
	template <class t_event>
	t_ownable_event_properties_general_page(UINT id, char const* table_name, t_event_properties_parent_sheet& sheet,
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

	t_editor_ownable_event_base&                   m_event;
	bool                                           m_modified;
	t_editor_ownable_event_base::t_player_set      m_players;
	t_editor_ownable_event_base::t_player_type_set m_player_types;
	CButton                                        m_player_buttons[k_player_color_count];
	CButton                                        m_player_type_buttons[k_event_player_type_count];
};

template <class t_base>
bool t_ownable_event_properties_general_page<t_base>::is_modified() const
{
	return t_base::is_modified() || m_modified;
}

template <class t_base>
void t_ownable_event_properties_general_page<t_base>::DoDataExchange(CDataExchange* pDX)
{
	int i;

	t_base::DoDataExchange(pDX);
	for (i = 0; i < k_player_color_count; i++)
		DDX_Control(pDX, k_player_button_ids[i], m_player_buttons[i]);
	for (i = 0; i < k_event_player_type_count; i++)
		DDX_Control(pDX, k_player_type_button_ids[i], m_player_type_buttons[i]);
}

template <class t_base>
BOOL t_ownable_event_properties_general_page<t_base>::OnCommand(WPARAM wParam, LPARAM lParam)
{
	if (lParam != 0 && HIWORD(wParam) == BN_CLICKED)
	{
		int player = find_player_button(LOWORD(wParam));

		if (player < k_player_color_count)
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
BOOL t_ownable_event_properties_general_page<t_base>::OnInitDialog()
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
void t_ownable_event_properties_general_page<t_base>::OnOK()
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
void t_ownable_event_properties_general_page<t_base>::init_player_buttons()
{
	int i;

	for (i = 0; i < k_player_color_count; i++)
		m_player_buttons[i].SetCheck(m_players[i]);
}

template <class t_base>
void t_ownable_event_properties_general_page<t_base>::init_player_type_buttons()
{
	int i;

	for (i = 0; i < k_event_player_type_count; i++)
		m_player_type_buttons[i].SetCheck(m_player_types[i]);
}

// The last button of a group cannot be switched off.
template <class t_base>
void t_ownable_event_properties_general_page<t_base>::toggle_player(int player)
{
	m_players.flip(player);
	if (m_players.none())
		m_players.flip(player);
	m_player_buttons[player].SetCheck(m_players[player]);
}

template <class t_base>
void t_ownable_event_properties_general_page<t_base>::toggle_player_type(int player_type)
{
	m_player_types.flip(player_type);
	if (m_player_types.none())
		m_player_types.flip(player_type);
	m_player_type_buttons[player_type].SetCheck(m_player_types[player_type]);
}

#endif
