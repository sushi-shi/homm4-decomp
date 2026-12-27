#ifndef EDIT_OWNABLE_EVENT_H
#define EDIT_OWNABLE_EVENT_H

#include "editor_ownable_event.h"
#include "script_context_type.h"

class CWnd;
class t_edit_script_context;

// Show the properties of an event in a dialog. True if the event was changed.
//
// Evidence: the name of the file stands in the type information of its dialogs' classes. The
// function's name is ours: that of the file, as with the game's dialogs.
bool edit_ownable_event(CWnd* parent, t_editor_ownable_built_in_event& event, t_script_context script_context,
                        t_edit_script_context const& context);

#endif
