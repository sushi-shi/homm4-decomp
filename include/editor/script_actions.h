// The parts of the panel for an action (scripts.h): each kind of action has a panel with what it needs, below the choice of
// the kind. Kinds that need the same have it from one class.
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

	// The fields of one kind of action. They begin with an action of that kind, or, for nullptr, with a new one. They fill
	// their controls in onInit, when the controls have the installed texts.
	class t_action_fields : public dialogs::Dialog
	{
	public:
		using Dialog::Dialog;

		// Takes the values out of the controls. False, after a message, if they do not make an action.
		virtual bool apply() { return true; }
		virtual std::unique_ptr<t_editor_script_action> value() const = 0;
	};

	using t_fields_maker = std::unique_ptr<t_action_fields> (*)(t_script_place const& place, t_editor_script_action const* action);
	using t_fields_makers = std::array<t_fields_maker, k_script_action_type_count>;

	template <t_script_action_type t_type>
	using t_action_of = typename t_editor_script_action_class<t_type>::t_class;

	template <class t_fields, t_script_action_type t_type>
	std::unique_ptr<t_action_fields> make_fields(t_script_place const& place, t_editor_script_action const* action)
	{
		return std::make_unique<t_fields>(place, static_cast<t_action_of<t_type> const*>(action));
	}

	// Kinds whose fields are of the same class template.
	template <template <t_script_action_type> class t_fields, t_script_action_type... t_types>
	void add_fields(t_fields_makers& makers)
	{
		((makers[t_types] = &make_fields<t_fields<t_types>, t_types>), ...);
	}

	void add_simple_fields(t_fields_makers& makers);
	void add_nested_fields(t_fields_makers& makers);

	// The dialog of edit_action (scripts.h) for some of the kinds. The first gives nullptr if the player cancelled.
	std::unique_ptr<t_editor_script_action> create_action(t_script_place const& place, t_action_set const& allowed);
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
	void show_targets(dialogs::Dialog& dialog, t_script_context where, t_target selected)
	{
		auto& box = dialog.get<dialogs::Combo>(IDC_SCRIPT_TARGET);

		for (auto target = t_target(0); target < t_target(t_script_target_count<t_target>::k_count); enum_incr(target))
			if (is_valid(where, target))
				add_choice(box, get_target_name(target), target);
		box.select(box.itemWith(selected));
	}
}

#endif
