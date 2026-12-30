// The editors of the scripts: what an action does and what a condition asks.
//
//     +-----------------------------+
//     | What type of action ...?    |   the kind of action
//     | [Give artifacts          v] |
//     | --------------------------- |
//     | Select Target:              |   what belongs to this kind
//     | [The current hero        v] |
//     | ...                         |
//     +-----------------------------+
//
// A page or a dialog has such a panel in place of a frame (place_panel in inventory.h).
#ifndef EDITOR_SCRIPTS_H
#define EDITOR_SCRIPTS_H

#include <memory>

#include "dialogs/Dialog.h"
#include "editor_script_action.h"
#include "editor_script_expression.h"
#include "script_context_type.h"

class t_edit_script_context_info;

namespace editor
{
	template <class t_value>
	class t_script_pane : public dialogs::Dialog
	{
	public:
		using Dialog::Dialog;

		// Takes the fields. False, after a message, if they do not make an action or a condition.
		virtual bool apply() = 0;
		// A copy of what the fields said last.
		virtual std::unique_ptr<t_value> value() const = 0;
	};

	using t_action_pane = t_script_pane<t_editor_script_action>;
	using t_condition_pane = t_script_pane<t_editor_script_boolean_expression>;

	// The context has to last as long as the panel. script_actions.cpp and script_expressions.cpp
	std::unique_ptr<t_action_pane> action_pane(t_editor_script_action const& action, t_script_context where,
	                                          t_edit_script_context_info const& context);
	std::unique_ptr<t_condition_pane> condition_pane(t_editor_script_boolean_expression const& condition, t_script_context where,
	                                                t_edit_script_context_info const& context);

	// The same panels in dialogs of their own. True if the player accepted something else.
	bool edit_action(std::unique_ptr<t_editor_script_action>& action, t_script_context where,
	                 t_edit_script_context_info const& context);
	bool edit_expression(std::unique_ptr<t_editor_script_boolean_expression>& condition, t_script_context where,
	                     t_edit_script_context_info const& context);
	bool edit_expression(std::unique_ptr<t_editor_script_numeric_expression>& number, t_script_context where,
	                     t_edit_script_context_info const& context);
}

#endif
