// The dialogs for the actions that hold other actions, a condition, a number or troops, from the original's
// create_script_action.cpp and in its order.
#include "precompiled.h"

#include "script_actions.h"

#include <algorithm>
#include <type_traits>
#include <utility>

#include "campaign_editor_strings.h"
#include "convert_newlines.h"
#include "edit_script_context_info.h"
#include "editor_script_expression_traits.h"
#include "inventory.h"
#include "scripts.h"

namespace
{
	using namespace dialogs;
	using editor::add_factories;
	using editor::t_action_dialog;
	using editor::t_action_of;
	using editor::t_action_set;
	using editor::t_script_place;

	using t_action_ptr = std::unique_ptr<t_editor_script_action>;

	// Two actions of which one happens. The original has them twice, in t_branch_action_dialog_base and in
	// t_combat_subaction_dialog. Each has a text and a button beside it:
	//
	//     If yes
	//     [ Give 3 gems to the current player.   ] [Edit...]
	//     If no
	//     [ Do nothing.                          ] [Edit...]
	class t_branches
	{
	public:
		t_branches(Dialog& dialog, t_script_place const& place, t_editor_script_branch_action_base const* from)
			: m_dialog(dialog), m_place(place),
			  m_true_subaction(from ? from->get_true_subaction().clone() : std::make_unique<t_editor_script_sequence>()),
			  m_false_subaction(from ? from->get_false_subaction().clone() : std::make_unique<t_editor_script_sequence>())
		{
			m_dialog.on(Event::Click, IDC_EDIT_TRUE_SUBACTION, [this](i32, i32) { return edit(m_true_subaction); });
			m_dialog.on(Event::Click, IDC_EDIT_FALSE_SUBACTION, [this](i32, i32) { return edit(m_false_subaction); });
		}
		t_branches(t_branches const&) = delete;
		t_branches& operator=(t_branches const&) = delete;

		void show()
		{
			m_dialog.control(IDC_TRUE_SUBACTION).setText(m_true_subaction->get_description(m_place.context));
			m_dialog.control(IDC_FALSE_SUBACTION).setText(m_false_subaction->get_description(m_place.context));
		}

		t_action_ptr get_true_subaction() const { return m_true_subaction->clone(); }
		t_action_ptr get_false_subaction() const { return m_false_subaction->clone(); }

	private:
		bool edit(t_action_ptr& action)
		{
			if (editor::edit_action(action, m_place.where, m_place.context))
				show();
			return true;
		}

		Dialog& m_dialog;
		t_script_place m_place;
		t_action_ptr m_true_subaction;
		t_action_ptr m_false_subaction;
	};

	class t_conditional_dialog : public t_action_dialog
	{
	public:
		t_conditional_dialog(t_script_place const& place, t_editor_script_conditional const* action)
			: t_action_dialog(IDD_SCRIPT_CONDITIONAL), m_place(place), m_branches(*this, place, action),
			  m_condition(action ? action->get_condition().clone() : t_traits::default_expression())
		{
			onClick(IDC_EDIT_SCRIPT_CONDITION, &t_conditional_dialog::on_edit_condition);
		}

		void onInit() override
		{
			m_branches.show();
			control(IDC_SCRIPT_CONDITION).setText(m_condition->get_description());
		}

		t_action_ptr get_action() const override
		{
			return std::make_unique<t_editor_script_conditional>(m_condition->clone(), m_branches.get_true_subaction(),
			                                                     m_branches.get_false_subaction());
		}

	private:
		using t_traits = t_editor_script_expression_traits<t_editor_script_boolean_expression>;

		void on_edit_condition()
		{
			if (editor::edit_expression(m_condition, m_place.where, m_place.context))
				control(IDC_SCRIPT_CONDITION).setText(m_condition->get_description());
		}

		t_script_place m_place;
		t_branches m_branches;
		std::unique_ptr<t_editor_script_boolean_expression> m_condition;
	};

	class t_question_dialog : public t_action_dialog
	{
	public:
		t_question_dialog(t_script_place const& place, t_editor_script_question const* action)
			: t_action_dialog(IDD_SCRIPT_QUESTION), m_branches(*this, place, action), m_text(action ? action->get_text() : "")
		{
		}

		void onInit() override
		{
			m_branches.show();
			control(IDC_SCRIPT_QUESTION).setText(m_text);
		}

		// Retail bug: the other texts lose the carriage returns that come from the edit, but a question keeps them in the map.
		bool apply() override
		{
			m_text = control(IDC_SCRIPT_QUESTION).text();
			return true;
		}

		t_action_ptr get_action() const override
		{
			return std::make_unique<t_editor_script_question>(m_text, m_branches.get_true_subaction(), m_branches.get_false_subaction());
		}

	private:
		t_branches m_branches;
		std::string m_text;
	};

	template <t_script_action_type t_type>
	class t_set_variable_dialog : public t_action_dialog
	{
		using t_action = t_action_of<t_type>;
		using t_expression = std::remove_cvref_t<decltype(std::declval<t_action const&>().get_expression())>;
		using t_traits = t_editor_script_expression_traits<t_expression>;

	public:
		t_set_variable_dialog(t_script_place const& place, t_action const* action)
			: t_action_dialog(IDD_SCRIPT_SET_VARIABLE), m_place(place), m_name(action ? action->get_variable_name() : ""),
			  m_expression(action ? action->get_expression().clone() : t_traits::default_expression())
		{
			onFocusLost(IDC_VARIABLE_NAME, &t_set_variable_dialog::on_kill_focus_name);
			onClick(IDC_EDIT_VARIABLE_EXPRESSION, &t_set_variable_dialog::on_edit_expression);
		}

		void onInit() override
		{
			for (auto const& name : t_traits::get_names(m_place.context))
				box().add(name);
			box().setText(m_name);
			control(IDC_VARIABLE_EXPRESSION).setText(m_expression->get_description());
		}

		bool apply() override
		{
			auto name = box().text();

			if (!is_valid_variable_name(name))
			{
				editor::refuse_action(k_invalid_script_variable_name_str);
				box().focus();
				return false;
			}
			m_name = name;
			add_name(name);
			return true;
		}

		t_action_ptr get_action() const override { return std::make_unique<t_action>(m_name, m_expression->clone()); }

	private:
		Combo& box() const { return get<Combo>(IDC_VARIABLE_NAME); }

		// Retail bug: the name is in the lists for variables from now on, even if this dialog is cancelled. It goes again when
		// the properties of the object or the map close, unless a script uses it.
		bool add_name(std::string const& name)
		{
			auto const& names = t_traits::get_names(m_place.context);

			if (names.find(name) != names.end())
				return false;
			t_traits::add_name(m_place.context, name);
			return true;
		}

		void on_kill_focus_name()
		{
			auto name = box().text();

			if (is_valid_variable_name(name) && add_name(name))
				box().add(name);
		}

		void on_edit_expression()
		{
			if (editor::edit_expression(m_expression, m_place.where, m_place.context))
				control(IDC_VARIABLE_EXPRESSION).setText(m_expression->get_description());
		}

		t_script_place m_place;
		std::string m_name;
		std::unique_ptr<t_expression> m_expression;
	};

	// A list of actions. The player puts them in order by dragging.
	class t_sequence_dialog_base : public t_action_dialog
	{
	public:
		void onInit() override
		{
			for (auto const& action : m_subactions)
				add_action(*action);
			on_selection_changed();
		}

	protected:
		using t_action_vector = t_editor_script_sequence_base::t_action_vector;

		t_sequence_dialog_base(i32 id, t_script_place const& place, t_action_set const& allowed, t_editor_script_sequence_base const* action)
			: t_action_dialog(id), m_place(place), m_allowed(allowed), m_list(get<List>(IDC_SCRIPT_SUBACTIONS))
		{
			if (action)
				for (i32 i = 0; i < action->get_subaction_count(); ++i)
					m_subactions.push_back(action->get_subaction(i).clone());
			m_list.setDrag([](i32, i32) { return true; });
			onMove(IDC_SCRIPT_SUBACTIONS, &t_sequence_dialog_base::on_drop);
			onDoubleClick(IDC_SCRIPT_SUBACTIONS, &t_sequence_dialog_base::on_action_double_clicked);
			onClick(IDC_EDIT_BUTTON, &t_sequence_dialog_base::on_edit_clicked);
			onClick(IDC_NEW_BUTTON, &t_sequence_dialog_base::on_new_clicked);
			onClick(IDC_REMOVE_BUTTON, &t_sequence_dialog_base::on_remove_clicked);
			onSelect(IDC_SCRIPT_SUBACTIONS, &t_sequence_dialog_base::on_selection_changed);
			onKey(IDC_SCRIPT_SUBACTIONS, &t_sequence_dialog_base::on_key_to_item);
		}

		t_action_vector const& get_subactions() const { return m_subactions; }

	private:
		i32 add_action(t_editor_script_action const& action) { return m_list.add(action.get_description(m_place.context)); }

		// The list has the new order already.
		void on_drop(i32 source, i32 destination)
		{
			auto action = m_subactions[source];

			m_subactions.erase(m_subactions.begin() + source);
			m_subactions.insert(m_subactions.begin() + destination, action);
		}

		void on_action_double_clicked()
		{
			if (m_list.selected() != -1)
				on_edit_clicked();
		}

		void on_edit_clicked()
		{
			i32 index = m_list.selected();
			auto action = m_subactions[index]->clone();

			if (editor::edit_action(action, m_place, m_allowed))
			{
				m_list.insert(index + 1, action->get_description(m_place.context));
				m_list.removeItem(index);
				m_list.select(index);
				m_subactions[index] = std::move(action);
			}
		}

		void on_new_clicked()
		{
			auto action = editor::create_script_action(m_place, m_allowed);

			if (action)
			{
				m_list.select(add_action(*action));
				m_subactions.push_back(std::move(action));
				on_selection_changed();
			}
		}

		void on_remove_clicked()
		{
			i32 index = m_list.selected();

			m_list.removeItem(index);
			m_subactions.erase(m_subactions.begin() + index);
			m_list.select(std::min(index, m_list.count() - 1));
			on_selection_changed();
		}

		void on_selection_changed()
		{
			bool selected = m_list.selected() != -1;

			control(IDC_EDIT_BUTTON).enable(selected);
			control(IDC_REMOVE_BUTTON).enable(selected);
		}

		bool on_key_to_item(KeyPress press)
		{
			if (press.key != Key::Delete || m_list.selected() == -1)
				return false;
			on_remove_clicked();
			return true;
		}

		t_script_place m_place;
		t_action_set m_allowed;
		t_action_vector m_subactions;
		List& m_list;
	};

	class t_sequence_dialog : public t_sequence_dialog_base
	{
	public:
		t_sequence_dialog(t_script_place const& place, t_editor_script_sequence const* action)
			: t_sequence_dialog_base(IDD_SCRIPT_SEQUENCE, place, t_action_set().set(), action)
		{
		}

		t_action_ptr get_action() const override { return std::make_unique<t_editor_script_sequence>(get_subactions()); }
	};

	// What can happen along with a message: rewards and punishments, but nothing that asks, fights or decides.
	t_action_set allowed_actions()
	{
		t_action_set result;

		for (auto type : { k_script_build_building,          k_script_decrease_cur_spell_points,
		                   k_script_decrease_damage,         k_script_decrease_luck,
		                   k_script_decrease_max_hit_points, k_script_decrease_max_spell_points,
		                   k_script_decrease_morale,         k_script_decrease_population,
		                   k_script_decrease_speed,          k_script_give_artifacts,
		                   k_script_give_creatures,          k_script_give_materials,
		                   k_script_give_skill,              k_script_give_spell,
		                   k_script_increase_cur_movement,   k_script_increase_cur_spell_points,
		                   k_script_increase_damage,         k_script_increase_experience,
		                   k_script_increase_experience_level, k_script_increase_luck,
		                   k_script_increase_max_hit_points, k_script_increase_max_spell_points,
		                   k_script_increase_morale,         k_script_increase_population,
		                   k_script_increase_skill,          k_script_increase_speed,
		                   k_script_no_op,                   k_script_take_artifacts,
		                   k_script_take_creatures,          k_script_take_materials })
			result.set(type);
		return result;
	}

	class t_display_text_dialog : public t_sequence_dialog_base
	{
	public:
		t_display_text_dialog(t_script_place const& place, t_editor_script_display_text const* action)
			: t_sequence_dialog_base(IDD_SCRIPT_DISPLAY_TEXT, place, allowed_actions(), action), m_text(action ? action->get_text() : "")
		{
		}

		void onInit() override
		{
			t_sequence_dialog_base::onInit();
			control(IDC_SCRIPT_DISPLAY_TEXT).setText(m_text);
		}

		bool apply() override
		{
			m_text = remove_carriage_returns(control(IDC_SCRIPT_DISPLAY_TEXT).text());
			return true;
		}

		t_action_ptr get_action() const override { return std::make_unique<t_editor_script_display_text>(m_text, get_subactions()); }

	private:
		std::string m_text;
	};

	// The panels behind the tabs of a battle. All of them are there from the beginning, so all of them are asked at the end.
	class t_combat_target_dialog : public Dialog
	{
	public:
		t_combat_target_dialog(t_script_place const& place, t_script_army_target target)
			: Dialog(IDD_SCRIPT_COMBAT_TARGET), m_where(place.where), m_target(target)
		{
		}

		void onInit() override { editor::init_target_box(*this, m_where, m_target); }
		void apply() { editor::take_choice(*this, IDC_SCRIPT_TARGET, m_target); }
		t_script_army_target target() const { return m_target; }

	private:
		t_script_context m_where;
		t_script_army_target m_target;
	};

	class t_combat_troops_dialog : public Dialog
	{
	public:
		t_combat_troops_dialog(t_script_place const& place, t_editor_army_troops const* troops)
			: Dialog(IDD_SCRIPT_COMBAT_TROOPS), m_troops(IDD_COMBAT_TROOPS, troops, place.context, true)
		{
			if (troops)
				m_taken = *troops;
		}

		void onInit() override { editor::place_panel(*this, IDC_PANE, m_troops); }

		bool apply()
		{
			m_taken = m_troops.troops;
			if (!m_taken.is_empty())
				return true;
			editor::refuse_action(k_script_action_requires_at_least_one_stack_str);
			return false;
		}

		t_editor_army_troops const& troops() const { return m_taken; }

	private:
		editor::t_troops m_troops;
		t_editor_army_troops m_taken;
	};

	class t_combat_subaction_dialog : public Dialog
	{
	public:
		t_combat_subaction_dialog(t_script_place const& place, t_editor_script_combat const* action)
			: Dialog(IDD_SCRIPT_COMBAT_SUBACTIONS), branches(*this, place, action)
		{
		}

		void onInit() override { branches.show(); }

		t_branches branches;
	};

	class t_combat_dialog : public t_action_dialog
	{
	public:
		t_combat_dialog(t_script_place const& place, t_editor_script_combat const* action)
			: t_action_dialog(IDD_SCRIPT_COMBAT),
			  m_army(place, action ? action->get_target() : editor::first_target<t_script_army_target>(place.where)),
			  m_enemy(place, action ? &action->get_opponents() : nullptr), m_outcome(place, action),
			  m_tabs(get<TabStrip>(IDC_SCRIPT_COMBAT_TABS))
		{
			onSelect(IDC_SCRIPT_COMBAT_TABS, &t_combat_dialog::on_tab_selected);
		}

		void onInit() override
		{
			auto& frame = control(IDC_PANE);

			for (auto* page : pages())
			{
				editor::translate_dialog(*page);
				page->create(*this);
				page->placeAt(frame);
			}
			frame.remove();
			m_tabs.add(k_script_combat_target_tab_label_str);
			m_tabs.add(k_script_combat_troops_tab_label_str);
			m_tabs.add(k_script_combat_subaction_tab_label_str);
			on_tab_selected();
		}

		bool apply() override
		{
			m_army.apply();
			return m_enemy.apply();
		}

		t_action_ptr get_action() const override
		{
			return std::make_unique<t_editor_script_combat>(m_army.target(), m_enemy.troops(), m_outcome.branches.get_true_subaction(),
			                                               m_outcome.branches.get_false_subaction());
		}

	private:
		std::array<Dialog*, 3> pages() { return { &m_army, &m_enemy, &m_outcome }; }

		void on_tab_selected()
		{
			i32 index = 0;

			for (auto* page : pages())
				page->show(index++ == m_tabs.selected());
		}

		t_combat_target_dialog m_army;
		t_combat_troops_dialog m_enemy;
		t_combat_subaction_dialog m_outcome;
		TabStrip& m_tabs;
	};
}

void editor::add_nested_factories(t_action_dialog_table& factories)
{
	add_factories<t_set_variable_dialog, k_script_set_boolean_variable, k_script_set_numeric_variable>(factories);
	factories[k_script_combat] = &create_action_dialog<t_combat_dialog, k_script_combat>;
	factories[k_script_conditional] = &create_action_dialog<t_conditional_dialog, k_script_conditional>;
	factories[k_script_display_text] = &create_action_dialog<t_display_text_dialog, k_script_display_text>;
	factories[k_script_question] = &create_action_dialog<t_question_dialog, k_script_question>;
	factories[k_script_sequence] = &create_action_dialog<t_sequence_dialog, k_script_sequence>;
}
