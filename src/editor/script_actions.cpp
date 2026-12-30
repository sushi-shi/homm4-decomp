// The choice of what a script does: the panel for an action, and the dialog around it. The original's create_script_action.cpp.
#include "precompiled.h"

#include "scripts.h"

#include <cassert>
#include <utility>

#include "campaign_editor_strings.h"
#include "editor_window.h"
#include "inventory.h"
#include "script_actions.h"

namespace
{
	using namespace dialogs;
	using editor::t_action_dialog;
	using editor::t_action_set;
	using editor::t_script_place;

	using t_action_ptr = std::unique_ptr<t_editor_script_action>;

	t_external_string const* const k_action_names[k_script_action_type_count] = {
		&k_script_action_build_building_str,
		&k_script_action_change_owner_str,
		&k_script_action_clear_loss_condition_text_str,
		&k_script_action_clear_loss_message_str,
		&k_script_action_clear_victory_condition_text_str,
		&k_script_action_clear_victory_message_str,
		&k_script_action_combat_str,
		&k_script_action_conditional_str,
		&k_script_action_decrease_cur_spell_points_str,
		&k_script_action_decrease_damage_str,
		&k_script_action_decrease_luck_str,
		&k_script_action_decrease_max_hit_points_str,
		&k_script_action_decrease_max_spell_points_str,
		&k_script_action_decrease_morale_str,
		&k_script_action_decrease_population_str,
		&k_script_action_decrease_speed_str,
		&k_script_action_delete_adv_objects_str,
		&k_script_action_disable_std_victory_condition_str,
		&k_script_action_display_text_str,
		&k_script_action_enable_std_victory_condition_str,
		&k_script_action_give_artifacts_str,
		&k_script_action_give_creatures_str,
		&k_script_action_give_materials_str,
		&k_script_action_give_skill_str,
		&k_script_action_give_spell_str,
		&k_script_action_increase_cur_movement_str,
		&k_script_action_increase_cur_spell_points_str,
		&k_script_action_increase_damage_str,
		&k_script_action_increase_experience_str,
		&k_script_action_increase_experience_level_str,
		&k_script_action_increase_luck_str,
		&k_script_action_increase_max_hit_points_str,
		&k_script_action_increase_max_spell_points_str,
		&k_script_action_increase_morale_str,
		&k_script_action_increase_population_str,
		&k_script_action_increase_skill_str,
		&k_script_action_increase_speed_str,
		&k_script_action_no_op_str,
		&k_script_action_lose_str,
		&k_script_action_question_str,
		&k_script_action_remove_script_str,
		&k_script_action_remove_this_adv_object_str,
		&k_script_action_sequence_str,
		&k_script_action_set_boolean_variable_str,
		&k_script_action_set_loss_condition_text_str,
		&k_script_action_set_loss_message_str,
		&k_script_action_set_numeric_variable_str,
		&k_script_action_set_victory_condition_text_str,
		&k_script_action_set_victory_message_str,
		&k_script_action_take_artifacts_str,
		&k_script_action_take_creatures_str,
		&k_script_action_take_materials_str,
		&k_script_action_trigger_event_str,
		&k_script_action_win_str,
	};

	std::unique_ptr<t_action_dialog> create_action_dialog(t_script_action_type type, t_script_place const& place,
	                                                      t_editor_script_action const* action)
	{
		static auto const factories = [] {
			editor::t_action_dialog_table all{};

			editor::add_simple_factories(all);
			editor::add_nested_factories(all);
			return all;
		}();

		assert(factories[type]);
		return factories[type](place, action);
	}

	class t_action_pane : public editor::t_action_pane
	{
	public:
		// nullptr for a new action.
		t_action_pane(t_script_place const& place, t_script_action_type type, t_editor_script_action const* action,
		              t_action_set const& allowed)
			: t_script_pane(IDD_SCRIPT_ACTION_PANE), m_place(place), m_type(type), m_allowed(allowed),
			  m_dialog(create_action_dialog(type, place, action))
		{
			onSelect(IDC_ACTION_TYPE, &t_action_pane::on_type_changed);
		}

		void onInit() override
		{
			auto& kinds = get<Combo>(IDC_ACTION_TYPE);

			for (auto type = k_script_build_building; type < k_script_action_type_count; enum_incr(type))
				if (m_allowed[type] && available(type, m_place.where))
					editor::add_choice(kinds, *k_action_names[type], type);
			kinds.select(kinds.itemWith(m_type));
			editor::place_panel(*this, IDC_PANE, *m_dialog);
		}

		bool apply() override { return m_dialog->apply(); }
		t_action_ptr value() const override { return m_dialog->get_action(); }

	private:
		// Another kind begins anew. Nothing of the last one stays.
		void on_type_changed()
		{
			auto type = m_type;

			editor::take_choice(*this, IDC_ACTION_TYPE, type);
			if (type == m_type)
				return;
			auto dialog = create_action_dialog(type, m_place, nullptr);

			editor::place_panel(*this, m_dialog->id(), *dialog);
			m_dialog = std::move(dialog);
			m_type = type;
		}

		t_script_place m_place;
		t_script_action_type m_type;
		t_action_set m_allowed;
		std::unique_ptr<t_action_dialog> m_dialog;
	};

	class t_create_action_dialog : public Dialog
	{
	public:
		t_create_action_dialog(t_script_place const& place, t_script_action_type type, t_editor_script_action const* action,
		                       t_action_set const& allowed)
			: Dialog(IDD_CREATE_SCRIPT_ACTION), m_pane(place, type, action, allowed)
		{
			editor::translate_dialog(*this);
		}

		void onInit() override { editor::place_panel(*this, IDC_PANE, m_pane); }

		void onOK() override
		{
			if (m_pane.apply())
				Dialog::onOK();
		}

		t_action_ptr value() const { return m_pane.value(); }

	private:
		t_action_pane m_pane;
	};
}

namespace editor
{
	t_action_ptr create_script_action(t_script_place const& place, t_action_set const& allowed)
	{
		t_create_action_dialog dialog(place, k_script_no_op, nullptr, allowed);

		return dialog.run() == IDOK ? dialog.value() : nullptr;
	}

	bool edit_action(t_action_ptr& action, t_script_place const& place, t_action_set const& allowed)
	{
		t_create_action_dialog dialog(place, action->get_type(), action.get(), allowed);

		if (dialog.run() != IDOK)
			return false;
		auto changed = dialog.value();

		if (changed->equals(*action))
			return false;
		action = std::move(changed);
		return true;
	}

	bool edit_action(t_action_ptr& action, t_script_context where, t_edit_script_context_info const& context)
	{
		return edit_action(action, { where, context }, t_action_set().set());
	}

	std::unique_ptr<t_action_pane> action_pane(t_editor_script_action const& action, t_script_context where,
	                                          t_edit_script_context_info const& context)
	{
		return std::make_unique<::t_action_pane>(t_script_place{ where, context }, action.get_type(), &action, t_action_set().set());
	}

	void refuse_action(std::string const& reason)
	{
		messageBox(reason, k_window_title, Buttons::OK, Sign::Warning);
	}
}
