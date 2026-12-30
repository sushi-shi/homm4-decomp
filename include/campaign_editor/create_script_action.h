// The controls for a script: the choice of its action, whose dialogs it opens.
//
// Evidence: the class and the name of the file are in the type information. The names of the
// function and of the members are ours.
#ifndef CREATE_SCRIPT_ACTION_H
#define CREATE_SCRIPT_ACTION_H

#include <memory>

#include "editor_script_action.h"
#include "script_context_type.h"

class t_edit_script_context_info;

// A dialog inside of another one.
class t_script_action_pane : public CDialog
{
public:
	virtual std::auto_ptr<t_editor_script_action> get_action() const = 0; // a copy
}; // SIZE(t_script_action_pane, 0x5c)

std::auto_ptr<t_script_action_pane> create_script_action_pane(CWnd* parent, t_script_context script_context,
                                                              t_edit_script_context_info const& context,
                                                              t_editor_script_action const& action);

#endif
