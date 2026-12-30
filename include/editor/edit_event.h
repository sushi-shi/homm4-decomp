// The dialogs of the events, those of a map and those of its objects.
//
//     +-[General]-[Effects]-[Script]-+
//     | Name: [Winter begins       ] |   General: what its kind of event has of a name, days and players
//     | Day [7]  ( ) Never           |   Effects: a message and materials, but not of a continuous event
//     |          (o) Every [56] days |   Script:  what else happens
//     | [x] Red Player  [ ] Blue ... |
//     +------------------------------+
#ifndef EDITOR_EDIT_EVENT_H
#define EDITOR_EDIT_EVENT_H

#include "editor_global_event.h"
#include "editor_ownable_event.h"
#include "script_context_type.h"

class t_edit_script_context_info;

namespace editor
{
	// Both have a dialog for each of the eight kinds of events in these two headers. The first says whether the player
	// changed the event, and the second whether the player wants the new one.
	template <class t_event>
	bool edit_event(t_event& event, t_script_context where, t_edit_script_context_info const& context);
	template <class t_event>
	bool create_event(t_event& event, t_script_context where, t_edit_script_context_info const& context);
}

#endif
