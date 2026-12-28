#ifndef ABSTRACT_SCRIPTABLE_ARMY_TRAITS_H
#define ABSTRACT_SCRIPTABLE_ARMY_TRAITS_H

#include "campaign_editor_strings.h"
#include "complex_scriptable_properties_events_page.h"
#include "editor_abstract_scriptable_army.h"
#include "external_string.h"
#include "resource.h"

// The events page of an army or a monster.
//
// Evidence: the names of the four tables are constants of an object without functions, which stands
// between abstract_resource_cache and abstract_stationary_adv_object. All names are ours.
template <>
struct t_complex_scriptable_traits<t_editor_abstract_scriptable_army>
{
	enum
	{
		k_events_page_id = IDD_ARMY_EVENTS,
		k_built_in_event_list_id = IDD_ARMY_BUILT_IN_EVENT_LIST,
		k_timed_event_list_id = IDD_ARMY_TIMED_EVENT_LIST,
		k_named_event_list_id = IDD_ARMY_NAMED_EVENT_LIST,

		k_built_in_event_count = k_army_scriptable_event_count
	};

	static char const k_events_page_table_name[];
	static char const k_built_in_event_list_table_name[];
	static char const k_timed_event_list_table_name[];
	static char const k_named_event_list_table_name[];

	static std::string const& get_built_in_event_name(int event)
	{
		static t_external_string const* const k_names[k_army_scriptable_event_count] = {
			&k_army_event_begin_combat_str,
			&k_army_event_lose_combat_str,
			&k_army_event_win_combat_str,
		};

		return *k_names[event];
	}
	static t_script_context get_script_context() // of the events that are not built in
	{
		return k_script_context_army;
	}
};

#endif
