// The Events pages: lists of what happens with an object or on a map, and when.
#ifndef EDITOR_EVENTS_H
#define EDITOR_EVENTS_H

#include <memory>

class t_edit_script_context_info;
class t_editor_abstract_scriptable_army;
class t_editor_abstract_scriptable_hero;
class t_editor_adventure_map;
class t_editor_garrisoned_adv_object;
class t_editor_ownable_scriptable_stationary_adv_object;
class t_editor_town_base;

namespace editor
{
	class t_map_page;
	class t_object_page;

	// The page edits the object or the map that it gets, a copy, when its sheet is accepted. That and the context have to
	// last as long as the page. A town's page tells its scripts what kind of town it is.
	//
	// They give nullptr as long as the pages are not ported: the sheets do without them then. events.cpp
	std::unique_ptr<t_object_page> events_page(t_editor_abstract_scriptable_army& army, t_edit_script_context_info const& context);
	std::unique_ptr<t_object_page> events_page(t_editor_abstract_scriptable_hero& hero, t_edit_script_context_info const& context);
	std::unique_ptr<t_object_page> events_page(t_editor_garrisoned_adv_object& object, t_edit_script_context_info const& context);
	std::unique_ptr<t_object_page> events_page(t_editor_ownable_scriptable_stationary_adv_object& object,
	                                          t_edit_script_context_info const& context);
	std::unique_ptr<t_object_page> events_page(t_editor_town_base& town, t_edit_script_context_info const& context);
	std::unique_ptr<t_map_page> events_page(t_editor_adventure_map& map, t_edit_script_context_info const& context);
}

#endif
