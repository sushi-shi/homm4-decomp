// The Events pages are still to be ported.
#include "precompiled.h"

#include "events.h"

#include "edit_object.h"
#include "map_page.h"

namespace editor
{
	std::unique_ptr<t_object_page> events_page(t_editor_abstract_scriptable_army&, t_edit_script_context_info const&)
	{
		return nullptr;
	}

	std::unique_ptr<t_object_page> events_page(t_editor_abstract_scriptable_hero&, t_edit_script_context_info const&)
	{
		return nullptr;
	}

	std::unique_ptr<t_object_page> events_page(t_editor_garrisoned_adv_object&, t_edit_script_context_info const&)
	{
		return nullptr;
	}

	std::unique_ptr<t_object_page> events_page(t_editor_ownable_scriptable_stationary_adv_object&, t_edit_script_context_info const&)
	{
		return nullptr;
	}

	std::unique_ptr<t_object_page> events_page(t_editor_town_base&, t_edit_script_context_info const&)
	{
		return nullptr;
	}

	std::unique_ptr<t_map_page> events_page(t_editor_adventure_map&, t_edit_script_context_info const&)
	{
		return nullptr;
	}
}
