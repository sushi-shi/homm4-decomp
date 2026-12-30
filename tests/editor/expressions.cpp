// The panels and dialogs for the conditions and numbers of the scripts.
#include "precompiled.h"

#include "editor_test.h"

#include <filesystem>
#include <iostream>
#include <map>
#include <set>
#include <utility>
#include <vector>

#include "campaign_editor_strings.h"
#include "edit_context.h"
#include "editor_quest_origin_site.h"
#include "editor_script_action_subtypes.h"
#include "editor_script_crawler.h"
#include "editor_script_expression_values.h"
#include "editor_script_target_names.h"
#include "editor_scriptable_object.h"
#include "inventory.h"
#include "map_size.h"
#include "objects.h"
#include "platform/file.h"
#include "scripts.h"

namespace
{
	using namespace dialogs;
	using editor_test::check;

	using t_condition = t_editor_script_boolean_expression;
	using t_number = t_editor_script_numeric_expression;

	t_script_boolean_expression_type const k_conditions = k_script_boolean_expression_type_count;
	t_script_numeric_expression_type const k_numbers = k_script_numeric_expression_type_count;

	Dialog& panel(Dialog const& dialog)
	{
		for (auto* child : dialog.children())
			if (auto* inside = dynamic_cast<Dialog*>(child))
				return *inside;
		throw std::runtime_error("There is no panel in dialog " + std::to_string(dialog.id()));
	}

	void choose_value(Dialog& dialog, i32 id, i32 value)
	{
		i32 place = dialog.get<Combo>(id).itemWith(value);

		check(place >= 0, "Control " + std::to_string(id) + " has no item " + std::to_string(value));
		choose(dialog, id, place);
	}

	// The fields for a kind, in the dialog for an expression.
	template <class t_type>
	Dialog& fields_for(Dialog& dialog, t_type type)
	{
		auto& pane = panel(dialog);

		choose_value(pane, IDC_EXPRESSION_TYPE, type);
		return panel(pane);
	}

	// Makes an expression as the player does, from "false" or 0. The kinds with operands add the steps for these.
	class t_player : public t_editor_script_numeric_expression_visitor, public t_editor_script_boolean_expression_visitor
	{
	public:
		using t_editor_script_numeric_expression_visitor::visit;
		using t_editor_script_boolean_expression_visitor::visit;

		explicit t_player(Script& script) : m_script(script) {}

		template <class t_expression>
		void enter(t_expression const& expression)
		{
			expression.accept(*this);
			// Kinds without fields have no visit below.
			if (!m_entered)
				fill(expression, [](Dialog& fields) { check(fields.children().empty(), "A kind without fields has some."); });
			m_entered = false;
		}

		void visit(t_editor_script_creatures_in_army const& expression) override
		{
			choose_two(expression, IDC_CREATURE_TYPE, expression.get_creature_type());
		}
		void visit(t_editor_script_hero_skill_mastery const& expression) override
		{
			choose_two(expression, IDC_SCRIPT_SKILL, expression.get_skill_type());
		}
		void visit(t_editor_script_material_quantity const& expression) override
		{
			choose_two(expression, IDC_SCRIPT_MATERIAL, expression.get_material());
		}
		void visit(t_editor_script_player_is_color const& expression) override
		{
			choose_two(expression, IDC_SCRIPT_PLAYER_COLOR, expression.get_color());
		}
		void visit(t_editor_script_targeted_alignment_boolean_expression<k_script_boolean_army_has_alignment, t_script_army_target> const& expression) override
		{
			choose_two(expression, IDC_SCRIPT_ALIGNMENT, expression.get_alignment());
		}
		void visit(t_editor_script_targeted_alignment_boolean_expression<k_script_boolean_player_is_alignment, t_script_player_target> const& expression) override
		{
			choose_two(expression, IDC_SCRIPT_ALIGNMENT, expression.get_alignment());
		}
		void visit(t_editor_script_can_give_skill const& expression) override
		{
			fill(expression, [&expression](Dialog& fields) {
				choose_value(fields, IDC_SCRIPT_TARGET, expression.get_target());
				choose_value(fields, IDC_SCRIPT_SKILL, expression.get_skill_type());
				press(fields, IDC_MASTERY_BASIC + i32(expression.get_mastery()));
			});
		}

		void visit(t_editor_script_targeted_numeric_expression<k_script_numeric_hero_experience_level, t_script_hero_target> const& expression) override { choose_target(expression); }
		void visit(t_editor_script_targeted_numeric_expression<k_script_numeric_player_number, t_script_player_target> const& expression) override { choose_target(expression); }
		void visit(t_editor_script_targeted_numeric_expression<k_script_numeric_total_creatures_in_army, t_script_army_target> const& expression) override { choose_target(expression); }
		void visit(t_editor_script_targeted_numeric_expression<k_script_numeric_total_heroes_in_army, t_script_army_target> const& expression) override { choose_target(expression); }
		void visit(t_editor_script_simple_player_boolean_expression<k_script_boolean_player_is_computer> const& expression) override { choose_target(expression); }
		void visit(t_editor_script_simple_player_boolean_expression<k_script_boolean_player_is_eliminated> const& expression) override { choose_target(expression); }
		void visit(t_editor_script_simple_player_boolean_expression<k_script_boolean_player_is_human> const& expression) override { choose_target(expression); }

		void visit(t_editor_script_targeted_specific_hero_boolean_expression<k_script_boolean_army_has_hero, t_script_army_target> const& expression) override
		{
			name_with_target(expression, IDC_HERO_NAME, expression.get_hero_name());
		}
		void visit(t_editor_script_targeted_specific_hero_boolean_expression<k_script_boolean_player_owns_hero, t_script_player_target> const& expression) override
		{
			name_with_target(expression, IDC_HERO_NAME, expression.get_hero_name());
		}
		void visit(t_editor_script_player_owns_town const& expression) override
		{
			name_with_target(expression, IDC_SCRIPT_TOWN_NAME, expression.get_town_name());
		}
		void visit(t_editor_script_specific_hero_boolean_expression<k_script_boolean_hero_is_dead> const& expression) override
		{
			name(expression, IDC_HERO_NAME, expression.get_hero_name());
		}
		void visit(t_editor_script_specific_hero_boolean_expression<k_script_boolean_hero_is_imprisoned> const& expression) override
		{
			name(expression, IDC_HERO_NAME, expression.get_hero_name());
		}
		void visit(t_editor_script_boolean_variable const& expression) override { name(expression, IDC_VARIABLE_NAME, expression.get_name()); }
		void visit(t_editor_script_numeric_variable const& expression) override { name(expression, IDC_VARIABLE_NAME, expression.get_name()); }

		void visit(t_editor_script_numeric_literal const& expression) override
		{
			fill(expression, [&expression](Dialog& fields) {
				type(fields, IDC_LITERAL, std::to_string(std::abs(expression.get_value())));
				if (expression.get_value() < 0)
					press(fields, IDC_NEGATIVE);
			});
		}
		// The larger number first: they change places.
		void visit(t_editor_script_random_number const& expression) override
		{
			fill(expression, [&expression](Dialog& fields) {
				type(fields, IDC_RANDOM_MIN, std::to_string(expression.get_max_value()));
				type(fields, IDC_RANDOM_MAX, std::to_string(expression.get_min_value()));
			});
		}
		void visit(t_editor_script_has_artifact const& expression) override
		{
			fill(expression, [&expression](Dialog& fields) {
				auto& targets = fields.get<Combo>(IDC_SCRIPT_TARGET);
				auto wanted = expression.is_player_target() ? get_target_name(expression.get_player_target())
				                                            : get_target_name(expression.get_stack_target());

				for (i32 i = 0; i < targets.count(); ++i)
					if (targets.itemText(i) == wanted)
						choose(fields, IDC_SCRIPT_TARGET, i);
				press(fields, IDC_CHANGE_SCRIPT_ARTIFACT);
				check(fields.control(IDC_SCRIPT_ARTIFACT).text() == expression.get_artifact().get_name(), "Another artifact is shown.");
			});
			m_script.then([&expression](Dialog& artifacts) {
				check(artifacts.id() == IDD_CREATE_ARTIFACT
          && artifacts.get<List>(IDC_ARTIFACT_LIST).itemData(artifacts.get<List>(IDC_ARTIFACT_LIST).selected()) == k_artifact_adamantine_armor,
          "The choice of the artifact does not begin with the one there is.");
				choose(artifacts, IDC_ARTIFACT_LIST, artifacts.get<List>(IDC_ARTIFACT_LIST).itemWith(expression.get_artifact().get_type()));
				press(artifacts, IDOK);
			});
		}

		void visit(t_editor_script_multiplicative_expression<k_script_numeric_divided_by> const& expression) override { enter_two(expression); }
		void visit(t_editor_script_multiplicative_expression<k_script_numeric_remainder> const& expression) override { enter_two(expression); }
		void visit(t_editor_script_multiplicative_expression<k_script_numeric_times> const& expression) override { enter_two(expression); }
		void visit(t_editor_script_additive_expression<k_script_numeric_minus> const& expression) override { enter_two(expression); }
		void visit(t_editor_script_additive_expression<k_script_numeric_plus> const& expression) override { enter_two(expression); }
		void visit(t_editor_script_binary_logical_expression<k_script_boolean_and> const& expression) override { enter_two(expression); }
		void visit(t_editor_script_binary_logical_expression<k_script_boolean_or> const& expression) override { enter_two(expression); }
		void visit(t_editor_script_relational_expression<k_script_boolean_equals> const& expression) override { enter_two(expression); }
		void visit(t_editor_script_relational_expression<k_script_boolean_greater_than> const& expression) override { enter_two(expression); }
		void visit(t_editor_script_relational_expression<k_script_boolean_greater_than_or_equals> const& expression) override { enter_two(expression); }
		void visit(t_editor_script_relational_expression<k_script_boolean_less_than> const& expression) override { enter_two(expression); }
		void visit(t_editor_script_relational_expression<k_script_boolean_less_than_or_equals> const& expression) override { enter_two(expression); }
		void visit(t_editor_script_unary_arithmetic_expression<k_script_numeric_negate> const& expression) override { enter_one(expression); }
		void visit(t_editor_script_unary_logical_expression<k_script_boolean_not> const& expression) override { enter_one(expression); }

	private:
		Script& m_script;
		bool m_entered = false;

		template <class t_expression, class t_fill>
		void fill(t_expression const& expression, t_fill fill)
		{
			m_script.then([type = expression.get_type(), fill](Dialog& dialog) {
				fill(fields_for(dialog, type));
				press(dialog, IDOK);
			});
			m_entered = true;
		}

		template <class t_expression>
		void choose_target(t_expression const& expression)
		{
			fill(expression, [&expression](Dialog& fields) { choose_value(fields, IDC_SCRIPT_TARGET, expression.get_target()); });
		}

		template <class t_expression>
		void choose_two(t_expression const& expression, i32 id, i32 value)
		{
			fill(expression, [&expression, id, value](Dialog& fields) {
				choose_value(fields, IDC_SCRIPT_TARGET, expression.get_target());
				choose_value(fields, id, value);
			});
		}

		template <class t_expression>
		void name(t_expression const& expression, i32 id, std::string const& name)
		{
			fill(expression, [id, name](Dialog& fields) { type(fields, id, name); });
		}

		template <class t_expression>
		void name_with_target(t_expression const& expression, i32 id, std::string const& name)
		{
			fill(expression, [&expression, id, name](Dialog& fields) {
				choose_value(fields, IDC_SCRIPT_TARGET, expression.get_target());
				type(fields, id, name);
			});
		}

		template <class t_expression>
		void enter_two(t_expression const& expression)
		{
			fill(expression, [&expression](Dialog& fields) {
				check(!fields.control(IDC_EXPRESSION_OPERATOR).text().empty(), "The operator has no name.");
				press(fields, IDC_EDIT_LEFT_EXPRESSION);
				press(fields, IDC_EDIT_RIGHT_EXPRESSION);
				check(fields.control(IDC_LEFT_EXPRESSION).text() == expression.get_left_subexpression().get_description()
          && fields.control(IDC_RIGHT_EXPRESSION).text() == expression.get_right_subexpression().get_description(),
          "The operands have other descriptions.");
			});
			m_entered = false;
			enter(expression.get_left_subexpression());
			enter(expression.get_right_subexpression());
			m_entered = true;
		}

		template <class t_expression>
		void enter_one(t_expression const& expression)
		{
			fill(expression, [&expression](Dialog& fields) {
				press(fields, IDC_EDIT_SUBEXPRESSION);
				check(fields.control(IDC_SUBEXPRESSION).text() == expression.get_subexpression().get_description(),
          "The operand has another description.");
			});
			m_entered = false;
			enter(expression.get_subexpression());
			m_entered = true;
		}
	};

	std::unique_ptr<t_condition> start(t_condition const&)
	{
		return std::make_unique<t_editor_script_simple_boolean_expression<k_script_boolean_false>>();
	}
	std::unique_ptr<t_number> start(t_number const&) { return std::make_unique<t_editor_script_numeric_literal>(0); }

	std::unique_ptr<editor::t_condition_pane> pane_of(t_condition const& condition, t_script_context where, editor::t_edit_context const& context)
	{
		return editor::condition_pane(condition, where, context);
	}

	// Makes the expression from nothing, then opens it and accepts it as it is.
	template <class t_expression>
	void make(editor_test::t_session& session, t_expression const& wanted, t_script_context where, editor::t_edit_context const& context)
	{
		auto made = start(wanted);
		bool const is_start = made->equals(wanted);

		t_player(session.player).enter(wanted);
		check(editor::edit_expression(made, where, context) != is_start, "The dialog has another answer for: " + wanted.get_description());
		check(session.player.isDone() && made->equals(wanted), "Made \"" + made->get_description() + "\" instead of \"" + wanted.get_description() + '"');
		session.player.then([&wanted](Dialog& dialog) {
			auto& types = panel(dialog).template get<Combo>(IDC_EXPRESSION_TYPE);

			check(dialog.text().find('%') == std::string::npos && types.itemData(types.selected()) == wanted.get_type(), "The dialog shows another kind.");
			press(dialog, IDOK);
		});
		check(!editor::edit_expression(made, where, context) && made->equals(wanted), "The dialog changed by itself: " + wanted.get_description());
	}

	template <auto k_type>
	using t_boolean = typename t_editor_script_boolean_expression_class<k_type>::t_class;
	template <auto k_type>
	using t_numeric = typename t_editor_script_numeric_expression_class<k_type>::t_class;

	std::unique_ptr<t_number> number(i32 value) { return std::make_unique<t_editor_script_numeric_literal>(value); }

	// One of each kind.
	std::vector<std::unique_ptr<t_number>> all_numbers()
	{
		std::vector<std::unique_ptr<t_number>> all;

		all.push_back(std::make_unique<t_editor_script_creatures_in_army>(k_script_army_target_opposing, k_creature_mage));
		all.push_back(std::make_unique<t_numeric<k_script_numeric_day>>());
		all.push_back(std::make_unique<t_numeric<k_script_numeric_day_of_week>>());
		all.push_back(std::make_unique<t_numeric<k_script_numeric_divided_by>>(number(700), std::make_unique<t_numeric<k_script_numeric_week>>()));
		all.push_back(std::make_unique<t_numeric<k_script_numeric_hero_experience_level>>(k_script_hero_target_opposing_army_most_powerful));
		all.push_back(std::make_unique<t_editor_script_hero_skill_mastery>(k_script_hero_target_this_army_least_powerful, k_skill_scouting));
		all.push_back(number(-32767));
		all.push_back(std::make_unique<t_editor_script_material_quantity>(k_script_player_target_opposing, k_gems));
		all.push_back(std::make_unique<t_numeric<k_script_numeric_minus>>(number(3), std::make_unique<t_editor_script_numeric_variable>("Won_battles_2")));
		all.push_back(std::make_unique<t_numeric<k_script_numeric_month>>());
		all.push_back(std::make_unique<t_numeric<k_script_numeric_negate>>(std::make_unique<t_numeric<k_script_numeric_day_of_week>>()));
		all.push_back(std::make_unique<t_numeric<k_script_numeric_player_number>>(t_script_player_target(k_script_player_target_first_color + i32(k_player_teal))));
		all.push_back(std::make_unique<t_numeric<k_script_numeric_plus>>(number(1), number(2)));
		all.push_back(std::make_unique<t_editor_script_random_number>(12, 32767));
		all.push_back(std::make_unique<t_numeric<k_script_numeric_remainder>>(std::make_unique<t_numeric<k_script_numeric_day>>(), number(4)));
		all.push_back(std::make_unique<t_numeric<k_script_numeric_times>>(number(5), std::make_unique<t_numeric<k_script_numeric_plus>>(number(6), number(7))));
		all.push_back(std::make_unique<t_numeric<k_script_numeric_total_creatures_in_army>>(k_script_army_target_this));
		all.push_back(std::make_unique<t_numeric<k_script_numeric_total_heroes_in_army>>(k_script_army_target_opposing));
		all.push_back(std::make_unique<t_editor_script_numeric_variable>("Losses"));
		all.push_back(std::make_unique<t_numeric<k_script_numeric_week>>());
		all.push_back(std::make_unique<t_numeric<k_script_numeric_week_of_month>>());
		return all;
	}

	std::vector<std::unique_ptr<t_condition>> all_conditions()
	{
		std::vector<std::unique_ptr<t_condition>> all;
		auto day = [] { return std::make_unique<t_numeric<k_script_numeric_day>>(); };

		all.push_back(std::make_unique<t_boolean<k_script_boolean_and>>(
			std::make_unique<t_boolean<k_script_boolean_not>>(std::make_unique<t_editor_script_boolean_variable>("Gem_met_Emilia")),
			std::make_unique<t_boolean<k_script_boolean_greater_than>>(day(), number(7))));
		all.push_back(std::make_unique<t_boolean<k_script_boolean_army_has_alignment>>(k_script_army_target_opposing, k_town_might));
		all.push_back(std::make_unique<t_boolean<k_script_boolean_army_has_hero>>(k_script_army_target_opposing, "Gauldoth"));
		all.push_back(std::make_unique<t_editor_script_can_give_skill>(k_script_hero_target_opposing_army_any, k_skill_scouting, k_mastery_grandmaster));
		all.push_back(std::make_unique<t_boolean<k_script_boolean_equals>>(day(), number(-3)));
		all.push_back(std::make_unique<t_boolean<k_script_boolean_false>>());
		all.push_back(std::make_unique<t_boolean<k_script_boolean_greater_than>>(number(8), day()));
		all.push_back(std::make_unique<t_boolean<k_script_boolean_greater_than_or_equals>>(number(9), day()));
		all.push_back(std::make_unique<t_editor_script_has_artifact>(k_script_player_target_opposing, create_artifact(k_artifact_adamantine_shield)));
		all.push_back(std::make_unique<t_boolean<k_script_boolean_hero_is_dead>>("Elwin of the Woods"));
		all.push_back(std::make_unique<t_boolean<k_script_boolean_hero_is_imprisoned>>("Shaera"));
		all.push_back(std::make_unique<t_boolean<k_script_boolean_less_than>>(number(10), day()));
		all.push_back(std::make_unique<t_boolean<k_script_boolean_less_than_or_equals>>(number(11), day()));
		all.push_back(std::make_unique<t_boolean<k_script_boolean_not>>(std::make_unique<t_boolean<k_script_boolean_true>>()));
		all.push_back(std::make_unique<t_boolean<k_script_boolean_or>>(std::make_unique<t_boolean<k_script_boolean_true>>(),
		                                                              std::make_unique<t_boolean<k_script_boolean_player_is_human>>(k_script_player_target_owner)));
		all.push_back(std::make_unique<t_boolean<k_script_boolean_player_is_alignment>>(k_script_player_target_owner, k_town_chaos));
		all.push_back(std::make_unique<t_editor_script_player_is_color>(k_script_player_target_opposing, k_player_purple));
		all.push_back(std::make_unique<t_boolean<k_script_boolean_player_is_computer>>(k_script_player_target_opposing));
		all.push_back(std::make_unique<t_boolean<k_script_boolean_player_is_eliminated>>(t_script_player_target(k_script_player_target_first_color + i32(k_player_blue))));
		all.push_back(std::make_unique<t_boolean<k_script_boolean_player_is_human>>(k_script_player_target_opposing));
		all.push_back(std::make_unique<t_boolean<k_script_boolean_player_owns_hero>>(k_script_player_target_opposing, "Waerjak"));
		all.push_back(std::make_unique<t_editor_script_player_owns_town>(t_script_player_target(k_script_player_target_first_color), "Great Arcan"));
		all.push_back(std::make_unique<t_boolean<k_script_boolean_true>>());
		all.push_back(std::make_unique<t_editor_script_boolean_variable>("_done"));
		return all;
	}

	void make_all_kinds()
	{
		editor_test::t_session session;
		editor::t_document document(std::make_unique<t_editor_single_scenario_campaign>(k_small_map_size, 1));
		editor::t_edit_context context(document);
		auto const numbers = all_numbers();
		auto const conditions = all_conditions();

		check(numbers.size() == size_t(k_numbers) && conditions.size() == size_t(k_conditions), "A kind is missing here.");
		for (i32 i = 0; i < k_numbers; ++i)
		{
			check(numbers[i]->get_type() == i, "Wrong order here.");
			make(session, *numbers[i], k_script_context_hero_and_enemy, context);
		}
		for (i32 i = 0; i < k_conditions; ++i)
		{
			check(conditions[i]->get_type() == i, "Wrong order here.");
			make(session, *conditions[i], k_script_context_hero_and_enemy, context);
		}
		std::cout << "Made " << numbers.size() << " kinds of numbers and " << conditions.size() << " of conditions\n";

		// The names of the variables that came with them are offered by the next dialog.
		std::unique_ptr<t_number> variable = number(0);

		session.player.then([](Dialog& dialog) {
			auto& names = fields_for(dialog, k_script_numeric_variable).get<Combo>(IDC_VARIABLE_NAME);

			check(names.count() == 2 && names.itemText(0) == "Losses" && names.itemText(1) == "Won_battles_2", "The dialog offers other variables.");
			choose(panel(panel(dialog)), IDC_VARIABLE_NAME, 1);
			press(dialog, IDOK);
		});
		check(editor::edit_expression(variable, k_script_context_global, context) && variable->equals(t_editor_script_numeric_variable("Won_battles_2")),
        "The dialog did not take the variable from the list.");
	}

	// What an existing expression says is in the fields.
	void show_fields()
	{
		editor_test::t_session session;
		editor::t_document document(std::make_unique<t_editor_single_scenario_campaign>(k_small_map_size, 1));
		editor::t_edit_context context(document);
		auto shown = [&](auto expression, auto look, Script::Step inner = {}) {
			using t_base = std::conditional_t<std::is_base_of_v<t_number, typename decltype(expression)::element_type>, t_number, t_condition>;
			std::unique_ptr<t_base> value = std::move(expression);

			session.player.then([&look](Dialog& dialog) {
				look(panel(panel(dialog)));
				press(dialog, IDCANCEL);
			});
			if (inner)
				session.player.then(inner);
			check(!editor::edit_expression(value, k_script_context_town_and_enemy, context) && session.player.isDone(), "Cancel changed the expression.");
		};
		auto selected = [](Dialog& fields, i32 id) { return fields.get<Combo>(id).itemData(fields.get<Combo>(id).selected()); };

		shown(number(-25), [](Dialog& fields) {
			check(fields.control(IDC_LITERAL).text() == "25" && fields.get<Button>(IDC_NEGATIVE).check(), "Wrong fields of a number.");
			step(fields, IDC_LITERAL_SPIN, 1);
			check(fields.control(IDC_LITERAL).text() == "26", "The arrow did not step.");
		});
		shown(std::make_unique<t_editor_script_random_number>(3, 9), [](Dialog& fields) {
			check(fields.control(IDC_RANDOM_MIN).text() == "3" && fields.control(IDC_RANDOM_MAX).text() == "9", "Wrong fields of a random number.");
		});
		shown(std::make_unique<t_editor_script_creatures_in_army>(k_script_army_target_garrison, k_creature_mage), [&](Dialog& fields) {
			check(selected(fields, IDC_SCRIPT_TARGET) == k_script_army_target_garrison && selected(fields, IDC_CREATURE_TYPE) == k_creature_mage,
         "Wrong fields of the creatures.");
		});
		shown(std::make_unique<t_editor_script_can_give_skill>(k_script_hero_target_garrison_any, k_skill_scouting, k_mastery_expert), [&](Dialog& fields) {
			check(selected(fields, IDC_SCRIPT_TARGET) == k_script_hero_target_garrison_any && selected(fields, IDC_SCRIPT_SKILL) == k_skill_scouting
         && fields.radio(IDC_MASTERY_BASIC) == k_mastery_expert, "Wrong fields of a skill.");
		});
		shown(std::make_unique<t_editor_script_has_artifact>(k_script_stack_target_opposing_army, create_artifact(k_artifact_adamantine_shield)), [](Dialog& fields) {
			check(fields.get<Combo>(IDC_SCRIPT_TARGET).text() == get_target_name(k_script_stack_target_opposing_army)
         && fields.control(IDC_SCRIPT_ARTIFACT).text() == create_artifact(k_artifact_adamantine_shield)->get_name(), "Wrong fields of an artifact.");
			press(fields, IDC_CHANGE_SCRIPT_ARTIFACT);
			check(fields.control(IDC_SCRIPT_ARTIFACT).text() == create_artifact(k_artifact_adamantine_shield)->get_name(), "Cancel changed the artifact.");
		}, [](Dialog& artifacts) { press(artifacts, IDCANCEL); });
	}

	void refuse()
	{
		editor_test::t_session session;
		editor::t_document document(std::make_unique<t_editor_single_scenario_campaign>(k_small_map_size, 1));
		editor::t_edit_context context(document);
		std::unique_ptr<t_condition> condition = std::make_unique<t_boolean<k_script_boolean_true>>();
		std::unique_ptr<t_number> value = number(0);
		auto message = [&](std::string const& text) {
			session.player.then([text](Dialog& box) {
				bool said = false;

				for (auto* child : box.children())
					said = said || child->text() == captionShowing(text);
				check(said, "Another message than: " + text);
				press(box, IDOK);
			});
		};
		auto refused = [&](t_script_boolean_expression_type type, i32 id, std::string const& name, std::string const& text) {
			session.player.then([type, id, name](Dialog& dialog) {
				auto& fields = fields_for(dialog, type);

				editor_test::check(fields.control(id).text().empty(), "A new name is not empty.");
				dialogs::type(fields, id, name);
				press(dialog, IDOK);
				check(fields.control(id).hasFocus(), "The focus is not on the name that was refused.");
				press(dialog, IDCANCEL);
			});
			message(text);
			check(!editor::edit_expression(condition, k_script_context_garrison, context) && condition->get_type() == k_script_boolean_true,
         "A refused condition was taken.");
		};

		refused(k_script_boolean_hero_is_dead, IDC_HERO_NAME, "", k_invalid_script_hero_name_str);
		refused(k_script_boolean_player_owns_hero, IDC_HERO_NAME, "", k_invalid_script_hero_name_str);
		refused(k_script_boolean_player_owns_town, IDC_SCRIPT_TOWN_NAME, "", k_invalid_script_town_name_str);
		refused(k_script_boolean_variable, IDC_VARIABLE_NAME, "", k_invalid_script_variable_name_str);
		refused(k_script_boolean_variable, IDC_VARIABLE_NAME, "caf\xE9", k_invalid_script_variable_name_str);

		// Only the characters of a name can be typed. The name is there for others as soon as the focus goes elsewhere.
		session.player.then([](Dialog& dialog) {
			auto& fields = fields_for(dialog, k_script_boolean_variable);

			try
			{
				type(fields, IDC_VARIABLE_NAME, "two words");
			}
			catch (std::logic_error const&)
			{
				type(fields, IDC_VARIABLE_NAME, "one_word");
			}
			check(fields.control(IDC_VARIABLE_NAME).text() == "one_word", "A space could be typed into the name of a variable.");
			press(dialog, IDCANCEL);
		});
		check(!editor::edit_expression(condition, k_script_context_garrison, context) && context.get_boolean_variable_names().find("ONE_WORD") != context.get_boolean_variable_names().end(),
        "The name of the variable is not offered.");
		check(context.get_numeric_variable_names().begin() == context.get_numeric_variable_names().end(), "A condition's variable is offered as a number.");

		// A number that is too large becomes the largest one when the focus goes.
		session.player.then([](Dialog& dialog) {
			auto& fields = fields_for(dialog, k_script_numeric_literal);

			type(fields, IDC_LITERAL, "99999");
			fields.control(IDC_NEGATIVE).focus();
			check(fields.control(IDC_LITERAL).text() == "32767", "The number was not limited.");
			type(fields, IDC_LITERAL, "40000");
			press(dialog, IDOK);
		});
		check(editor::edit_expression(value, k_script_context_global, context) && value->equals(t_editor_script_numeric_literal(32767)), "A number is too large.");
		session.player.then([](Dialog& dialog) {
			auto& fields = fields_for(dialog, k_script_numeric_random);

			type(fields, IDC_RANDOM_MIN, "50000");
			type(fields, IDC_RANDOM_MAX, "60000");
			check(fields.control(IDC_RANDOM_MIN).text() == "32767", "The lowest number was not limited.");
			fields.control(IDC_RANDOM_MIN).focus();
			check(fields.control(IDC_RANDOM_MAX).text() == "32767", "The highest number was not limited.");
			type(fields, IDC_RANDOM_MIN, "");
			press(dialog, IDOK);
		});
		check(editor::edit_expression(value, k_script_context_global, context) && value->equals(t_editor_script_random_number(0, 32767)),
        "Wrong limits of a random number.");
	}

	// The panel in a page of a quest: every kind in every sort of script, with the targets that such a script has.
	void visit_contexts()
	{
		editor_test::t_session session;
		editor::t_document document(std::make_unique<t_editor_single_scenario_campaign>(k_small_map_size, 1));
		editor::t_edit_context context(document);
		i32 opened = 0;

		for (i32 where = 0; where < k_script_context_count; ++where)
			for (i32 i = 0; i < k_conditions; ++i)
			{
				Dialog quest(IDD_QUEST_SITE_CONDITION);
				auto pane = pane_of(t_boolean<k_script_boolean_false>(), t_script_context(where), context);

				editor::place_panel(quest, IDC_PANE, *pane);

				auto& types = pane->get<Combo>(IDC_EXPRESSION_TYPE);
				i32 row = types.itemWith(i);

				check((row >= 0) == available(t_script_boolean_expression_type(i), t_script_context(where)), "Wrong kinds of conditions.");
				if (row < 0)
					continue;
				check(!types.itemText(row).empty() && types.itemText(row)[0] != '%', "A kind has no name.");
				choose(*pane, IDC_EXPRESSION_TYPE, row);
				check(panel(*pane).rect().y > types.rect().y && pane->children().back() == &panel(*pane), "The fields are not below the kind.");
				if (auto* targets = dynamic_cast<Combo*>(panel(*pane).find(IDC_SCRIPT_TARGET)))
					check(targets->selected() == 0, "The first target is not selected.");
				check(pane->value()->get_type() == i, "The panel has another kind.");
				++opened;
			}
		std::cout << "Opened " << opened << " panels for conditions\n";
	}

	// Opens each condition and number of a script, and those inside of it. The kinds without a layer here stay as they are.
	class t_opener : public t_editor_script_crawler
	{
	public:
		t_opener(editor_test::t_session& session, editor::t_edit_context const& context) : m_session(session), m_context(context) {}

		using t_editor_script_crawler::visit;
		void visit(t_editor_script_conditional const& action) override { open(action.get_condition()); t_editor_script_crawler::visit(action); }
		void visit(t_editor_script_set_boolean_variable const& action) override { open(action.get_expression()); t_editor_script_crawler::visit(action); }
		void visit(t_editor_script_set_numeric_variable const& action) override { open(action.get_expression()); t_editor_script_crawler::visit(action); }
		void visit(t_editor_script_multiplicative_expression<k_script_numeric_divided_by> const& expression) override { open_operands(expression); }
		void visit(t_editor_script_multiplicative_expression<k_script_numeric_remainder> const& expression) override { open_operands(expression); }
		void visit(t_editor_script_multiplicative_expression<k_script_numeric_times> const& expression) override { open_operands(expression); }
		void visit(t_editor_script_additive_expression<k_script_numeric_minus> const& expression) override { open_operands(expression); }
		void visit(t_editor_script_additive_expression<k_script_numeric_plus> const& expression) override { open_operands(expression); }
		void visit(t_editor_script_binary_logical_expression<k_script_boolean_and> const& expression) override { open_operands(expression); }
		void visit(t_editor_script_binary_logical_expression<k_script_boolean_or> const& expression) override { open_operands(expression); }
		void visit(t_editor_script_relational_expression<k_script_boolean_equals> const& expression) override { open_operands(expression); }
		void visit(t_editor_script_relational_expression<k_script_boolean_greater_than> const& expression) override { open_operands(expression); }
		void visit(t_editor_script_relational_expression<k_script_boolean_greater_than_or_equals> const& expression) override { open_operands(expression); }
		void visit(t_editor_script_relational_expression<k_script_boolean_less_than> const& expression) override { open_operands(expression); }
		void visit(t_editor_script_relational_expression<k_script_boolean_less_than_or_equals> const& expression) override { open_operands(expression); }
		void visit(t_editor_script_unary_arithmetic_expression<k_script_numeric_negate> const& expression) override { open_operand(expression); }
		void visit(t_editor_script_unary_logical_expression<k_script_boolean_not> const& expression) override { open_operand(expression); }

		template <class t_expression>
		void open(t_expression const& expression)
		{
			auto value = expression.clone();
			bool offered = true;

			m_session.player.then([&](Dialog& dialog) {
				auto& pane = panel(dialog);
				auto* targets = dynamic_cast<Combo*>(panel(pane).find(IDC_SCRIPT_TARGET));

				offered = pane.template get<Combo>(IDC_EXPRESSION_TYPE).selected() >= 0 && (!targets || targets->selected() >= 0);
				press(dialog, IDOK);
			});
			bool const changed = editor::edit_expression(value, where, m_context);

			check(!changed && value->equals(expression), "The dialog changed \"" + expression.get_description() + "\" to \"" + value->get_description() + '"');
			check(offered, "The dialog does not offer what \"" + expression.get_description() + "\" says, in context " + std::to_string(where));
			++count;
			expression.accept(*this);
		}

		t_script_context where = k_script_context_global;
		i32 count = 0;

	private:
		editor_test::t_session& m_session;
		editor::t_edit_context const& m_context;

		template <class t_expression>
		void open_operands(t_expression const& expression)
		{
			open(expression.get_left_subexpression());
			open(expression.get_right_subexpression());
		}
		template <class t_expression>
		void open_operand(t_expression const& expression)
		{
			open(expression.get_subexpression());
		}
	};

	class t_receiver : public t_editor_script_action_enumeration_client, public t_editor_script_expression_enumeration_client
	{
	public:
		explicit t_receiver(t_opener& opener) : m_opener(opener) {}

		void receive(t_editor_script_action const& action, t_script_context where) override
		{
			m_opener.where = where;
			action.accept(m_opener);
		}
		void receive(t_condition const& condition, t_script_context where) override
		{
			m_opener.where = where;
			m_opener.open(condition);
		}
		void receive(t_number const& number, t_script_context where) override
		{
			m_opener.where = where;
			m_opener.open(number);
		}

	private:
		t_opener& m_opener;
	};

	// Every condition and number of the installed maps opens and stays what it is.
	void open_installed()
	{
		editor_test::t_session session;
		i32 count = 0;
		i32 maps = 0;

		for (auto const& entry : std::filesystem::recursive_directory_iterator(platform::installed_maps()))
		{
			if (entry.path().extension() != ".h4c")
				continue;
			editor::t_document document(editor::open_campaign(entry.path().string()));

			for (i32 position = 0; position < document.campaign().get_map_count(); ++position)
			{
				document.select(position);

				editor::t_edit_context context(document);
				t_opener opener(session, context);
				t_receiver receiver(opener);
				auto const& map = std::as_const(document.map());

				try
				{
					for (i32 id = map.get_first_object_id(); id != -1; id = map.get_next_object_id(id))
						if (auto* object = dynamic_cast<t_editor_scriptable_object const*>(&map.get_editor_object(id)))
						{
							object->enumerate_script_actions(receiver);
							object->enumerate_script_expressions(receiver);
						}
					for (auto const& event : map.get_continuous_events())
						receiver.receive(event.get_script(), k_script_context_global);
					for (auto const& event : map.get_timed_events())
						receiver.receive(event.get_script(), k_script_context_global);
					for (auto const& event : map.get_triggerable_events())
						receiver.receive(event.get_script(), k_script_context_global);
					for (auto const& event : map.get_placed_events())
						receiver.receive(event.get_script(), k_script_context_adv_object);
				}
				catch (std::exception const& error)
				{
					throw std::runtime_error(entry.path().filename().string() + ", scenario " + std::to_string(position + 1) + ": " + error.what());
				}
				count += opener.count;
				++maps;
			}
		}
		std::cout << "Opened " << count << " expressions of " << maps << " installed scenarios\n";
		check(count > 1000, "The installed maps have no conditions.");
	}

	// A condition goes with a quest into the file, and Undo brings the old one back.
	void save_quest()
	{
		editor_test::t_session session;
		auto& window = session.window;
		i32 id = editor_test::open_with<t_editor_quest_gate>(window);
		auto& document = *window.current();
		auto const old = editor_test::object_of<t_editor_quest_gate>(document, id).get_completion_condition().clone();
		auto copy = editor::copy_object(std::as_const(document.map()).get_editor_object(id));
		auto& gate = dynamic_cast<t_editor_quest_gate&>(*copy);
		editor::t_edit_context context(document);
		t_boolean<k_script_boolean_or> const wanted(
			std::make_unique<t_editor_script_has_artifact>(k_script_stack_target_this_army, create_artifact(k_artifact_adamantine_shield)),
			std::make_unique<t_boolean<k_script_boolean_equals>>(std::make_unique<t_editor_script_numeric_variable>("Keys"), number(-2)));
		std::unique_ptr<t_condition> condition = start(wanted);

		t_player(session.player).enter<t_condition>(wanted);
		check(editor::edit_expression(condition, gate.get_script_context(), context), "The condition was not accepted.");
		gate.set_completion_condition(std::move(condition));
		editor::replace_object(document, id, std::move(copy));

		auto const again = editor_test::reread(document);

		check(editor_test::object_of<t_editor_quest_gate>(*again, id).get_completion_condition().equals(wanted), "The file has another condition.");
		check(again->map().get_numeric_variable_names().find("keys") != again->map().get_numeric_variable_names().end(), "The map does not know the variable.");
		check(window.command(ID_EDIT_UNDO) && editor_test::object_of<t_editor_quest_gate>(document, id).get_completion_condition().equals(*old),
        "The condition could not be undone.");
	}
}

static editor_test::t_test const test("expressions", [] {
	make_all_kinds();
	show_fields();
	refuse();
	visit_contexts();
	save_quest();
	open_installed();
});
