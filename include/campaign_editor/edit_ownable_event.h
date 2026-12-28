#ifndef EDIT_OWNABLE_EVENT_H
#define EDIT_OWNABLE_EVENT_H

#include "editor_ownable_event.h"
#include "script_context_type.h"

class CWnd;
class t_edit_script_context_info;

// Show the properties of an event in a dialog. The first functions are true if the event was
// changed, the others if the maker of the map wants the new event.
//
// Evidence: the name of the file stands in the type information of its dialogs' classes. The
// functions' names are ours: the lists of events, which are templates, call them for all types.
bool edit_event(CWnd* parent, t_editor_ownable_built_in_event& event, t_script_context script_context,
                t_edit_script_context_info const& context);
bool edit_event(CWnd* parent, t_editor_ownable_timed_event& event, t_script_context script_context,
                t_edit_script_context_info const& context);
bool edit_event(CWnd* parent, t_editor_ownable_triggerable_event& event, t_script_context script_context,
                t_edit_script_context_info const& context);
bool edit_event(CWnd* parent, t_editor_ownable_continuous_event& event, t_script_context script_context,
                t_edit_script_context_info const& context);
bool create_event(CWnd* parent, t_editor_ownable_timed_event& event, t_script_context script_context,
                  t_edit_script_context_info const& context);
bool create_event(CWnd* parent, t_editor_ownable_triggerable_event& event, t_script_context script_context,
                  t_edit_script_context_info const& context);
bool create_event(CWnd* parent, t_editor_ownable_continuous_event& event, t_script_context script_context,
                  t_edit_script_context_info const& context);

#endif
