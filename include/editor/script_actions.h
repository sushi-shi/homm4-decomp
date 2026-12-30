// The parts of the panel for an action (scripts.h): each kind of action has a panel with what it needs, below the choice of
// the kind. Kinds that need the same have it from one class.
//
// The original has all of it in create_script_action.cpp, and the classes have its names. What it writes twice for a new action
// and for one that is there takes a pointer here, nullptr for a new one.
//
//     script_actions.cpp           the choice of the kind, and the dialog around it
//     script_actions_simple.cpp    kinds with a target, a number, a name or another choice
//     script_actions_nested.cpp    kinds with other actions, conditions or troops inside
#ifndef EDITOR_SCRIPT_ACTIONS_H
#define EDITOR_SCRIPT_ACTIONS_H

#include <array>
#include <bitset>
#include <memory>
#include <string>

#include "dialogs/Dialog.h"
#include "editor_layout.h"
#include "editor_script_action_subtypes.h"
#include "editor_script_target_names.h"
#include "enum_operators.h"

class t_edit_script_context_info;

namespace editor
{
	// The kinds that a dialog offers. Those that make no sense for the script are left out besides.
	using t_action_set = std::bitset<k_script_action_type_count>;

	// Where a script stands, and what its dialogs know of the map around it.
	struct t_script_place
	{
		t_script_context where;
		t_edit_script_context_info const& context;
	};

	// The fields of one kind of action, a panel in the original too. They begin with an action of that kind, or, for nullptr,
	// with a new one. They fill their controls in onInit, when the controls have the installed texts.
	class t_action_dialog : public dialogs::Dialog
	{
	public:
		using Dialog::Dialog;

		// Takes the values out of the controls. False, after a message, if they do not make an action.
		virtual bool apply() { return true; }
		virtual std::unique_ptr<t_editor_script_action> get_action() const = 0;
	};

	using t_action_dialog_factory = std::unique_ptr<t_action_dialog> (*)(t_script_place const& place,
	                                                                    t_editor_script_action const* action);
	using t_action_dialog_table = std::array<t_action_dialog_factory, k_script_action_type_count>;

	template <t_script_action_type t_type>
	using t_action_of = typename t_editor_script_action_class<t_type>::t_class;

	template <class t_dialog, t_script_action_type t_type>
	std::unique_ptr<t_action_dialog> create_action_dialog(t_script_place const& place, t_editor_script_action const* action)
	{
		return std::make_unique<t_dialog>(place, static_cast<t_action_of<t_type> const*>(action));
	}

	// Kinds whose fields are of the same class template.
	template <template <t_script_action_type> class t_dialog, t_script_action_type... t_types>
	void add_factories(t_action_dialog_table& factories)
	{
		((factories[t_types] = &create_action_dialog<t_dialog<t_types>, t_types>), ...);
	}

	void add_simple_factories(t_action_dialog_table& factories);
	void add_nested_factories(t_action_dialog_table& factories);

	// The dialog of edit_action (scripts.h) for some of the kinds. The first gives nullptr if the player cancelled.
	std::unique_ptr<t_editor_script_action> create_script_action(t_script_place const& place, t_action_set const& allowed);
	bool edit_action(std::unique_ptr<t_editor_script_action>& action, t_script_place const& place, t_action_set const& allowed);

	// Something is missing for the action.
	void refuse_action(std::string const& reason);

	inline void add_choice(dialogs::ItemControl& box, std::string const& text, i32 value)
	{
		box.setItemData(box.add(text), value);
	}

	// What a box says, or the value from before if it does not offer that one and the player chose no other. The original took
	// -1 then, which no map can have.
	template <class t_value>
	void take_choice(dialogs::Dialog const& dialog, i32 id, t_value& value)
	{
		value = t_value(dialog.get<dialogs::ItemControl>(id).selectedData(value));
	}

	template <class t_target>
	t_target first_target(t_script_context where)
	{
		auto target = t_target(0);

		while (!is_valid(where, target))
			enum_incr(target);
		return target;
	}

	template <class t_target>
	void init_target_box(dialogs::Dialog& dialog, t_script_context where, t_target selected)
	{
		auto& box = dialog.get<dialogs::Combo>(IDC_SCRIPT_TARGET);

		for (auto target = t_target(0); target < t_target(t_script_target_count<t_target>::k_count); enum_incr(target))
			if (is_valid(where, target))
				add_choice(box, get_target_name(target), target);
		box.select(box.itemWith(selected));
	}
}

#endif
