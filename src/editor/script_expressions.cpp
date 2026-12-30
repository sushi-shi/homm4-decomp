// The conditions and the numbers of the scripts: a panel to choose a kind, and below it the fields of that kind.
//
//     +-----------------------------------+
//     | What type of condition ...?       |
//     | [Is greater than               v] |
//     | --------------------------------- |
//     | +-------------------------------+ |
//     | | The current day        [Edit] | |
//     | |      Is greater than          | |   the fields, others for each kind
//     | | 7                      [Edit] | |
//     | +-------------------------------+ |
//     +-----------------------------------+
//
// An operand is an expression itself: Edit opens a dialog with such a panel for it.
#include "precompiled.h"

#include "scripts.h"

#include <algorithm>
#include <array>
#include <climits>
#include <cstdlib>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include "campaign_editor_strings.h"
#include "control_items.h"
#include "creature_traits.h"
#include "dialogs/Dialog.h"
#include "edit_script_context_info.h"
#include "editor_layout.h"
#include "editor_script_expression_traits.h"
#include "editor_script_expression_values.h"
#include "editor_script_target_names.h"
#include "editor_window.h"
#include "inventory.h"
#include "material_names.h"
#include "player_color.h"
#include "skill_properties.h"
#include "town_properties.h"

namespace
{
	using namespace dialogs;

	t_external_string const* const k_numeric_names[k_script_numeric_expression_type_count] = {
		&k_script_numeric_creatures_in_army_str,
		&k_script_numeric_day_str,
		&k_script_numeric_day_of_week_str,
		&k_script_numeric_divided_by_str,
		&k_script_numeric_hero_experience_level_str,
		&k_script_numeric_hero_skill_mastery_str,
		&k_script_numeric_literal_str,
		&k_script_numeric_material_quantity_str,
		&k_script_numeric_minus_str,
		&k_script_numeric_month_str,
		&k_script_numeric_negate_str,
		&k_script_numeric_player_number_str,
		&k_script_numeric_plus_str,
		&k_script_numeric_random_str,
		&k_script_numeric_remainder_str,
		&k_script_numeric_times_str,
		&k_script_numeric_total_creatures_in_army_str,
		&k_script_numeric_total_heroes_in_army_str,
		&k_script_numeric_variable_str,
		&k_script_numeric_week_str,
		&k_script_numeric_week_of_month_str,
	};

	t_external_string const* const k_boolean_names[k_script_boolean_expression_type_count] = {
		&k_script_boolean_and_str,
		&k_script_boolean_army_has_alignment_str,
		&k_script_boolean_army_has_hero_str,
		&k_script_boolean_can_give_skill_str,
		&k_script_boolean_equals_str,
		&k_script_boolean_false_str,
		&k_script_boolean_greater_than_str,
		&k_script_boolean_greater_than_or_equals_str,
		&k_script_boolean_has_artifact_str,
		&k_script_boolean_hero_is_dead_str,
		&k_script_boolean_hero_is_imprisoned_str,
		&k_script_boolean_less_than_str,
		&k_script_boolean_less_than_or_equals_str,
		&k_script_boolean_not_str,
		&k_script_boolean_or_str,
		&k_script_boolean_player_is_alignment_str,
		&k_script_boolean_player_is_color_str,
		&k_script_boolean_player_is_computer_str,
		&k_script_boolean_player_is_eliminated_str,
		&k_script_boolean_player_is_human_str,
		&k_script_boolean_player_owns_hero_str,
		&k_script_boolean_player_owns_town_str,
		&k_script_boolean_true_str,
		&k_script_boolean_variable_str,
	};

	std::string const& name_of(t_script_numeric_expression_type type) { return *k_numeric_names[type]; }
	std::string const& name_of(t_script_boolean_expression_type type) { return *k_boolean_names[type]; }

	// What the panel and the dialog need to know of numbers and of conditions.
	template <class t_expression>
	struct t_expression_traits;

	template <>
	struct t_expression_traits<t_editor_script_numeric_expression>
	{
		using t_type = t_script_numeric_expression_type;

		static constexpr i32 k_count = k_script_numeric_expression_type_count;
		static constexpr i32 k_pane = IDD_NUMERIC_EXPRESSION_PANE;
		static constexpr i32 k_dialog = IDD_CREATE_NUMERIC_EXPRESSION;
	};

	template <>
	struct t_expression_traits<t_editor_script_boolean_expression>
	{
		using t_type = t_script_boolean_expression_type;

		static constexpr i32 k_count = k_script_boolean_expression_type_count;
		static constexpr i32 k_pane = IDD_BOOLEAN_EXPRESSION_PANE;
		static constexpr i32 k_dialog = IDD_CREATE_BOOLEAN_EXPRESSION;
	};

	// The model's class for a kind.
	template <auto k_type>
	struct t_model;

	template <t_script_numeric_expression_type k_type>
	struct t_model<k_type>
	{
		using t_expression = t_editor_script_numeric_expression;
		using t_subtype = typename t_editor_script_numeric_expression_class<k_type>::t_class;
	};

	template <t_script_boolean_expression_type k_type>
	struct t_model<k_type>
	{
		using t_expression = t_editor_script_boolean_expression;
		using t_subtype = typename t_editor_script_boolean_expression_class<k_type>::t_class;
	};

	template <auto k_type>
	using t_expression_of = typename t_model<k_type>::t_expression;
	template <auto k_type>
	using t_subtype_of = typename t_model<k_type>::t_subtype;

	template <class t_value>
	void offer(Combo& box, std::string const& name, t_value value)
	{
		box.setItemData(box.add(name), value);
	}

	// All values of an enumeration, with one selected.
	template <class t_value>
	void offer_all(Combo& box, t_value count, std::string (*get_name)(t_value), t_value selected)
	{
		for (i32 i = 0; i < count; ++i)
			offer(box, get_name(t_value(i)), i);
		box.select(box.itemWith(selected));
	}

	// The names that the map has. The player can also type another one.
	void offer_names(Combo& box, t_editor_name_set const& names, std::string const& name)
	{
		for (auto const& known : names)
			box.add(known);
		box.setText(name);
	}

	bool reject(Control& field, std::string const& message)
	{
		messageBox(message, editor::k_window_title, Buttons::OK, Sign::Warning);
		field.focus();
		return false;
	}

	// The fields of one kind. The classes below begin with those of an expression, or with the usual ones for nullptr.
	template <class t_expression>
	class t_expression_dialog : public Dialog
	{
	public:
		// Takes the controls' values. False, after a message, if they do not make an expression.
		virtual bool apply() { return true; }
		// A copy of what the fields said last.
		virtual std::unique_ptr<t_expression> get_expression() const = 0;

	protected:
		explicit t_expression_dialog(i32 id) : Dialog(id) { editor::translate_dialog(*this); }

		Combo& combo(i32 id) const { return get<Combo>(id); }
	};

	// There is nothing to choose: always true, the current day.
	template <auto k_type>
	class t_simple_expression_dialog : public t_expression_dialog<t_expression_of<k_type>>
	{
	public:
		t_simple_expression_dialog(t_script_context, t_edit_script_context_info const&, t_subtype_of<k_type> const*)
			: t_expression_dialog<t_expression_of<k_type>>(IDD_SIMPLE_EXPRESSION)
		{
		}

		std::unique_ptr<t_expression_of<k_type>> get_expression() const override { return std::make_unique<t_subtype_of<k_type>>(); }
	};

	i32 const k_script_number_digits = 5;

	// The magnitude of a number: 0 to SHRT_MAX, in an edit with a spin.
	class t_number
	{
	public:
		t_number(Dialog& dialog, i32 edit, i32 spin, i32 value) : m_edit(dialog.get<Edit>(edit))
		{
			m_edit.setLimit(k_script_number_digits);
			m_edit.setText(std::to_string(value));
			dialog.get<Spin>(spin).setRange(0, SHRT_MAX);
		}

		i32 value() const { return editor::get_window_int(m_edit, 0, SHRT_MAX); }

		// When the focus leaves the edit.
		void limit() { editor::limit_window_int(m_edit, 0, SHRT_MAX); }

	private:
		Edit& m_edit;
	};

	class t_numeric_literal_dialog : public t_expression_dialog<t_editor_script_numeric_expression>
	{
	public:
		t_numeric_literal_dialog(t_script_context, t_edit_script_context_info const&, t_editor_script_numeric_literal const* expression)
			: t_expression_dialog(IDD_NUMERIC_LITERAL), m_value(expression ? expression->get_value() : 0),
			  m_number(*this, IDC_LITERAL, IDC_LITERAL_SPIN, std::abs(m_value))
		{
			get<Button>(IDC_NEGATIVE).setCheck(m_value < 0);
			onFocusLost(IDC_LITERAL, &t_numeric_literal_dialog::on_kill_focus_literal);
		}

		bool apply() override
		{
			m_value = get<Button>(IDC_NEGATIVE).check() ? -m_number.value() : m_number.value();
			return true;
		}

		std::unique_ptr<t_editor_script_numeric_expression> get_expression() const override
		{
			return std::make_unique<t_editor_script_numeric_literal>(m_value);
		}

	private:
		i32 m_value;
		t_number m_number;

		void on_kill_focus_literal() { m_number.limit(); }
	};

	class t_random_number_dialog : public t_expression_dialog<t_editor_script_numeric_expression>
	{
	public:
		t_random_number_dialog(t_script_context, t_edit_script_context_info const&, t_editor_script_random_number const* expression)
			: t_expression_dialog(IDD_RANDOM_NUMBER), m_min_value(expression ? expression->get_min_value() : 0),
			  m_max_value(expression ? expression->get_max_value() : 0),
			  m_min(*this, IDC_RANDOM_MIN, IDC_RANDOM_MIN_SPIN, m_min_value),
			  m_max(*this, IDC_RANDOM_MAX, IDC_RANDOM_MAX_SPIN, m_max_value)
		{
			onFocusLost(IDC_RANDOM_MIN, &t_random_number_dialog::on_kill_focus_min);
			onFocusLost(IDC_RANDOM_MAX, &t_random_number_dialog::on_kill_focus_max);
		}

		bool apply() override
		{
			std::tie(m_min_value, m_max_value) = std::minmax({ m_min.value(), m_max.value() });
			return true;
		}

		std::unique_ptr<t_editor_script_numeric_expression> get_expression() const override
		{
			return std::make_unique<t_editor_script_random_number>(m_min_value, m_max_value);
		}

	private:
		i32 m_min_value;
		i32 m_max_value;
		t_number m_min;
		t_number m_max;

		void on_kill_focus_min() { m_min.limit(); }
		void on_kill_focus_max() { m_max.limit(); }
	};

	// Two expressions with an operator between them.
	template <auto k_type, class t_operand>
	class t_binary_expression_dialog : public t_expression_dialog<t_expression_of<k_type>>
	{
	public:
		t_binary_expression_dialog(t_script_context where, t_edit_script_context_info const& context,
		                           t_subtype_of<k_type> const* expression)
			: t_expression_dialog<t_expression_of<k_type>>(IDD_BINARY_EXPRESSION), m_where(where), m_context(context),
			  m_left(expression ? expression->get_left_subexpression().clone() : t_traits::default_expression()),
			  m_right(expression ? expression->get_right_subexpression().clone() : t_traits::default_expression())
		{
			this->control(IDC_EXPRESSION_OPERATOR).setText(name_of(k_type));
			this->control(IDC_LEFT_EXPRESSION).setText(m_left->get_description());
			this->control(IDC_RIGHT_EXPRESSION).setText(m_right->get_description());
			this->onClick(IDC_EDIT_LEFT_EXPRESSION, &t_binary_expression_dialog::on_edit_left);
			this->onClick(IDC_EDIT_RIGHT_EXPRESSION, &t_binary_expression_dialog::on_edit_right);
		}

		std::unique_ptr<t_expression_of<k_type>> get_expression() const override
		{
			return std::make_unique<t_subtype_of<k_type>>(m_left->clone(), m_right->clone());
		}

	private:
		using t_traits = t_editor_script_expression_traits<t_operand>;

		t_script_context m_where;
		t_edit_script_context_info const& m_context;
		std::unique_ptr<t_operand> m_left;
		std::unique_ptr<t_operand> m_right;

		void edit_operand(std::unique_ptr<t_operand>& operand, i32 text)
		{
			if (editor::edit_expression(operand, m_where, m_context))
				this->control(text).setText(operand->get_description());
		}

		void on_edit_left() { edit_operand(m_left, IDC_LEFT_EXPRESSION); }
		void on_edit_right() { edit_operand(m_right, IDC_RIGHT_EXPRESSION); }
	};

	template <auto k_type, class t_operand>
	class t_unary_expression_dialog : public t_expression_dialog<t_expression_of<k_type>>
	{
	public:
		t_unary_expression_dialog(t_script_context where, t_edit_script_context_info const& context,
		                          t_subtype_of<k_type> const* expression)
			: t_expression_dialog<t_expression_of<k_type>>(IDD_UNARY_EXPRESSION), m_where(where), m_context(context),
			  m_operand(expression ? expression->get_subexpression().clone()
			                       : t_editor_script_expression_traits<t_operand>::default_expression())
		{
			this->control(IDC_EXPRESSION_OPERATOR).setText(name_of(k_type));
			this->control(IDC_SUBEXPRESSION).setText(m_operand->get_description());
			this->onClick(IDC_EDIT_SUBEXPRESSION, &t_unary_expression_dialog::on_edit_operand);
		}

		std::unique_ptr<t_expression_of<k_type>> get_expression() const override
		{
			return std::make_unique<t_subtype_of<k_type>>(m_operand->clone());
		}

	private:
		t_script_context m_where;
		t_edit_script_context_info const& m_context;
		std::unique_ptr<t_operand> m_operand;

		void on_edit_operand()
		{
			if (editor::edit_expression(m_operand, m_where, m_context))
				this->control(IDC_SUBEXPRESSION).setText(m_operand->get_description());
		}
	};

	// Whom the expression is about. A new one starts with the first target that the script has.
	template <auto k_type, class t_target>
	class t_targeted_expression_dialog : public t_expression_dialog<t_expression_of<k_type>>
	{
	public:
		bool apply() override
		{
			m_target = t_target(m_targets.selectedData(m_target));
			return true;
		}

	protected:
		t_targeted_expression_dialog(i32 id, t_script_context where, t_subtype_of<k_type> const* expression)
			: t_expression_dialog<t_expression_of<k_type>>(id), m_targets(this->combo(IDC_SCRIPT_TARGET))
		{
			for (i32 i = 0; i < t_script_target_count<t_target>::k_count; ++i)
				if (is_valid(where, t_target(i)))
					offer(m_targets, get_target_name(t_target(i)), i);
			m_target = expression ? expression->get_target() : t_target(m_targets.itemData(0));
			m_targets.select(m_targets.itemWith(m_target));
		}

		t_target target() const { return m_target; }

	private:
		Combo& m_targets;
		t_target m_target;
	};

	template <auto k_type, class t_target>
	class t_simple_targeted_expression_dialog : public t_targeted_expression_dialog<k_type, t_target>
	{
	public:
		t_simple_targeted_expression_dialog(t_script_context where, t_edit_script_context_info const&,
		                                    t_subtype_of<k_type> const* expression)
			: t_targeted_expression_dialog<k_type, t_target>(IDD_SIMPLE_TARGETED_EXPRESSION, where, expression)
		{
		}

		std::unique_ptr<t_expression_of<k_type>> get_expression() const override
		{
			return std::make_unique<t_subtype_of<k_type>>(this->target());
		}
	};

	// A target and one value of an enumeration.
	template <auto k_type, class t_target, class t_value>
	class t_targeted_choice_dialog : public t_targeted_expression_dialog<k_type, t_target>
	{
	public:
		bool apply() override
		{
			m_choice = t_value(m_choices.selectedData(m_choice));
			return t_targeted_expression_dialog<k_type, t_target>::apply();
		}

		std::unique_ptr<t_expression_of<k_type>> get_expression() const override
		{
			return std::make_unique<t_subtype_of<k_type>>(this->target(), m_choice);
		}

	protected:
		t_targeted_choice_dialog(i32 id, i32 box, t_script_context where, t_subtype_of<k_type> const* expression, t_value count,
		                std::string (*get_name)(t_value), t_value choice)
			: t_targeted_expression_dialog<k_type, t_target>(id, where, expression), m_choices(this->combo(box)), m_choice(choice)
		{
			offer_all(m_choices, count, get_name, choice);
		}

	private:
		Combo& m_choices;
		t_value m_choice;
	};

	class t_creatures_in_army_dialog
		: public t_targeted_choice_dialog<k_script_numeric_creatures_in_army, t_script_army_target, t_creature_type>
	{
	public:
		t_creatures_in_army_dialog(t_script_context where, t_edit_script_context_info const&,
		                           t_editor_script_creatures_in_army const* expression)
			: t_targeted_choice_dialog(IDD_CREATURES_IN_ARMY, IDC_CREATURE_TYPE, where, expression, k_creature_count, get_name,
			                  expression ? expression->get_creature_type() : k_creature_air_elemental)
		{
		}

	private:
		static std::string get_name(t_creature_type type) { return get_creature_name(type, 1, false, false); }
	};

	class t_hero_skill_mastery_dialog
		: public t_targeted_choice_dialog<k_script_numeric_hero_skill_mastery, t_script_hero_target, t_skill_type>
	{
	public:
		t_hero_skill_mastery_dialog(t_script_context where, t_edit_script_context_info const&,
		                            t_editor_script_hero_skill_mastery const* expression)
			: t_targeted_choice_dialog(IDD_HERO_SKILL_MASTERY, IDC_SCRIPT_SKILL, where, expression, k_skill_type_count, get_name,
			                  expression ? expression->get_skill_type() : k_skill_tactics)
		{
		}
	};

	class t_material_quantity_dialog
		: public t_targeted_choice_dialog<k_script_numeric_material_quantity, t_script_player_target, t_material>
	{
	public:
		t_material_quantity_dialog(t_script_context where, t_edit_script_context_info const&,
		                           t_editor_script_material_quantity const* expression)
			: t_targeted_choice_dialog(IDD_MATERIAL_QUANTITY, IDC_SCRIPT_MATERIAL, where, expression, k_material_count, get_name,
			                  expression ? expression->get_material() : k_gold)
		{
		}

	private:
		static std::string get_name(t_material material) { return get_material_name(material); }
	};

	class t_player_is_color_dialog
		: public t_targeted_choice_dialog<k_script_boolean_player_is_color, t_script_player_target, t_player_color>
	{
	public:
		t_player_is_color_dialog(t_script_context where, t_edit_script_context_info const&,
		                         t_editor_script_player_is_color const* expression)
			: t_targeted_choice_dialog(IDD_SCRIPT_PLAYER_IS_COLOR, IDC_SCRIPT_PLAYER_COLOR, where, expression, k_player_color_count,
			                  get_player_color_name, expression ? expression->get_color() : k_player_red)
		{
		}
	};

	template <auto k_type, class t_target>
	class t_targeted_alignment_boolean_expression_dialog : public t_targeted_choice_dialog<k_type, t_target, t_town_type>
	{
	public:
		t_targeted_alignment_boolean_expression_dialog(t_script_context where, t_edit_script_context_info const&,
		                                               t_subtype_of<k_type> const* expression)
			: t_targeted_choice_dialog<k_type, t_target, t_town_type>(IDD_TARGETED_ALIGNMENT_EXPRESSION, IDC_SCRIPT_ALIGNMENT, where,
			                                                 expression, k_town_type_count, get_alignment_name,
			                                                 expression ? expression->get_alignment() : k_town_life)
		{
		}
	};

	class t_can_give_skill_dialog : public t_targeted_expression_dialog<k_script_boolean_can_give_skill, t_script_hero_target>
	{
	public:
		t_can_give_skill_dialog(t_script_context where, t_edit_script_context_info const&,
		                        t_editor_script_can_give_skill const* expression)
			: t_targeted_expression_dialog(IDD_CAN_GIVE_SKILL, where, expression), m_skills(combo(IDC_SCRIPT_SKILL)),
			  m_skill(expression ? expression->get_skill_type() : k_skill_tactics),
			  m_mastery(expression ? expression->get_mastery() : k_mastery_basic)
		{
			offer_all(m_skills, k_skill_type_count, get_name, m_skill);
			setRadio(IDC_MASTERY_BASIC, m_mastery);
		}

		bool apply() override
		{
			m_skill = t_skill_type(m_skills.selectedData(m_skill));
			m_mastery = t_skill_mastery(radio(IDC_MASTERY_BASIC));
			return t_targeted_expression_dialog::apply();
		}

		std::unique_ptr<t_editor_script_boolean_expression> get_expression() const override
		{
			return std::make_unique<t_editor_script_can_give_skill>(target(), m_skill, m_mastery);
		}

	private:
		Combo& m_skills;
		t_skill_type m_skill;
		t_skill_mastery m_mastery;
	};

	// Takes a name that is not empty.
	bool take_name(Combo& box, std::string& name, std::string const& message)
	{
		if (box.text().empty())
			return reject(box, message);
		name = box.text();
		return true;
	}

	// A hero by name.
	template <auto k_type>
	class t_specific_hero_boolean_expression_dialog : public t_expression_dialog<t_expression_of<k_type>>
	{
	public:
		t_specific_hero_boolean_expression_dialog(t_script_context, t_edit_script_context_info const& context,
		                                          t_subtype_of<k_type> const* expression)
			: t_expression_dialog<t_expression_of<k_type>>(IDD_SPECIFIC_HERO_EXPRESSION), m_names(this->combo(IDC_HERO_NAME)),
			  m_name(expression ? expression->get_hero_name() : std::string())
		{
			offer_names(m_names, context.get_hero_names(), m_name);
		}

		bool apply() override { return take_name(m_names, m_name, k_invalid_script_hero_name_str); }

		std::unique_ptr<t_expression_of<k_type>> get_expression() const override
		{
			return std::make_unique<t_subtype_of<k_type>>(m_name);
		}

	private:
		Combo& m_names;
		std::string m_name;
	};

	// A target that has something by name.
	template <auto k_type, class t_target>
	class t_targeted_name_dialog : public t_targeted_expression_dialog<k_type, t_target>
	{
	public:
		bool apply() override
		{
			t_targeted_expression_dialog<k_type, t_target>::apply();
			return take_name(m_names, m_name, m_message);
		}

		std::unique_ptr<t_expression_of<k_type>> get_expression() const override
		{
			return std::make_unique<t_subtype_of<k_type>>(this->target(), m_name);
		}

	protected:
		t_targeted_name_dialog(i32 id, i32 box, t_script_context where, t_subtype_of<k_type> const* expression,
		               t_editor_name_set const& names, std::string const& name, t_external_string const& message)
			: t_targeted_expression_dialog<k_type, t_target>(id, where, expression), m_names(this->combo(box)), m_name(name),
			  m_message(message)
		{
			offer_names(m_names, names, name);
		}

	private:
		Combo& m_names;
		std::string m_name;
		t_external_string const& m_message;
	};

	template <auto k_type, class t_target>
	class t_targeted_specific_hero_boolean_expression_dialog : public t_targeted_name_dialog<k_type, t_target>
	{
	public:
		t_targeted_specific_hero_boolean_expression_dialog(t_script_context where, t_edit_script_context_info const& context,
		                                                   t_subtype_of<k_type> const* expression)
			: t_targeted_name_dialog<k_type, t_target>(IDD_TARGETED_HERO_EXPRESSION, IDC_HERO_NAME, where, expression, context.get_hero_names(),
			                                   expression ? expression->get_hero_name() : std::string(),
			                                   k_invalid_script_hero_name_str)
		{
		}
	};

	class t_player_owns_town_dialog : public t_targeted_name_dialog<k_script_boolean_player_owns_town, t_script_player_target>
	{
	public:
		t_player_owns_town_dialog(t_script_context where, t_edit_script_context_info const& context,
		                          t_editor_script_player_owns_town const* expression)
			: t_targeted_name_dialog(IDD_PLAYER_OWNS_TOWN, IDC_SCRIPT_TOWN_NAME, where, expression, context.get_town_names(),
			                 expression ? expression->get_town_name() : std::string(), k_invalid_script_town_name_str)
		{
		}
	};

	// Retail bug: the lists for variables offer a new name as soon as the focus leaves the box, even if this dialog is
	// cancelled. It goes again when the properties of the object or the map close, unless a script uses it.
	template <auto k_type>
	class t_variable_dialog : public t_expression_dialog<t_expression_of<k_type>>
	{
	public:
		t_variable_dialog(t_script_context, t_edit_script_context_info const& context, t_subtype_of<k_type> const* expression)
			: t_expression_dialog<t_expression_of<k_type>>(IDD_SCRIPT_VARIABLE), m_context(context), m_names(this->combo(IDC_VARIABLE_NAME)),
			  m_name(expression ? expression->get_name() : std::string())
		{
			offer_names(m_names, t_traits::get_names(context), m_name);
			m_names.setFilter(is_variable_name_char);
			this->onFocusLost(IDC_VARIABLE_NAME, &t_variable_dialog::add_name);
		}

		bool apply() override
		{
			if (!is_valid_variable_name(m_names.text()))
				return reject(m_names, k_invalid_script_variable_name_str);
			m_name = m_names.text();
			add_name();
			return true;
		}

		std::unique_ptr<t_expression_of<k_type>> get_expression() const override
		{
			return std::make_unique<t_subtype_of<k_type>>(m_name);
		}

	private:
		using t_traits = t_editor_script_expression_traits<t_expression_of<k_type>>;

		t_edit_script_context_info const& m_context;
		Combo& m_names;
		std::string m_name;

		void add_name()
		{
			auto name = m_names.text();
			auto const& names = t_traits::get_names(m_context);

			if (!is_valid_variable_name(name) || names.find(name) != names.end())
				return;
			t_traits::add_name(m_context, name);
			m_names.add(name);
		}
	};

	// Creatures or a player, and the artifact.
	class t_has_artifact_dialog : public t_expression_dialog<t_editor_script_boolean_expression>
	{
	public:
		t_has_artifact_dialog(t_script_context where, t_edit_script_context_info const&, t_editor_script_has_artifact const* expression)
			: t_expression_dialog(IDD_HAS_ARTIFACT), m_box(combo(IDC_SCRIPT_TARGET)),
			  m_artifact(expression ? expression->get_artifact().clone() : create_artifact(k_artifact_adamantine_armor))
		{
			offer_targets<t_script_stack_target>(where);
			offer_targets<t_script_player_target>(where);
			if (!expression)
				m_target = m_targets.front();
			else if (expression->is_player_target())
				m_target = expression->get_player_target();
			else
				m_target = expression->get_stack_target();
			m_box.select(i32(std::find(m_targets.begin(), m_targets.end(), m_target) - m_targets.begin()));
			show_artifact();
			onClick(IDC_CHANGE_SCRIPT_ARTIFACT, &t_has_artifact_dialog::on_change_clicked);
		}

		bool apply() override
		{
			if (m_box.selected() >= 0)
				m_target = m_targets.at(m_box.selected());
			return true;
		}

		std::unique_ptr<t_editor_script_boolean_expression> get_expression() const override
		{
			return std::visit([this](auto target) { return std::make_unique<t_editor_script_has_artifact>(target, m_artifact->clone()); },
			                  m_target);
		}

	private:
		using t_target = std::variant<t_script_stack_target, t_script_player_target>;

		Combo& m_box;
		std::vector<t_target> m_targets;
		t_target m_target;
		std::unique_ptr<t_editor_artifact> m_artifact;

		template <class t_targets>
		void offer_targets(t_script_context where)
		{
			for (i32 i = 0; i < t_script_target_count<t_targets>::k_count; ++i)
				if (is_valid(where, t_targets(i)))
				{
					m_box.add(get_target_name(t_targets(i)));
					m_targets.push_back(t_targets(i));
				}
		}

		void on_change_clicked()
		{
			auto artifact = editor::choose_artifact(k_artifact_slot_none, false, m_artifact->get_type());

			if (artifact && *m_artifact != *artifact)
			{
				m_artifact = std::move(artifact);
				show_artifact();
			}
		}

		void show_artifact() { control(IDC_SCRIPT_ARTIFACT).setText(m_artifact->get_name()); }
	};

	// Which fields a kind has: none, unless it stands here.
	template <auto k_type>
	struct t_expression_dialog_class : std::type_identity<t_simple_expression_dialog<k_type>> {};

	template <auto k_type>
	using t_binary_number = t_binary_expression_dialog<k_type, t_editor_script_numeric_expression>;
	template <auto k_type>
	using t_binary_condition = t_binary_expression_dialog<k_type, t_editor_script_boolean_expression>;

	template <> struct t_expression_dialog_class<k_script_numeric_creatures_in_army> :
		std::type_identity<t_creatures_in_army_dialog> {};
	template <> struct t_expression_dialog_class<k_script_numeric_divided_by> :
		std::type_identity<t_binary_number<k_script_numeric_divided_by>> {};
	template <> struct t_expression_dialog_class<k_script_numeric_hero_experience_level> :
		std::type_identity<t_simple_targeted_expression_dialog<k_script_numeric_hero_experience_level, t_script_hero_target>> {};
	template <> struct t_expression_dialog_class<k_script_numeric_hero_skill_mastery> :
		std::type_identity<t_hero_skill_mastery_dialog> {};
	template <> struct t_expression_dialog_class<k_script_numeric_literal> : std::type_identity<t_numeric_literal_dialog> {};
	template <> struct t_expression_dialog_class<k_script_numeric_material_quantity> :
		std::type_identity<t_material_quantity_dialog> {};
	template <> struct t_expression_dialog_class<k_script_numeric_minus> :
		std::type_identity<t_binary_number<k_script_numeric_minus>> {};
	template <> struct t_expression_dialog_class<k_script_numeric_negate> :
		std::type_identity<t_unary_expression_dialog<k_script_numeric_negate, t_editor_script_numeric_expression>> {};
	template <> struct t_expression_dialog_class<k_script_numeric_player_number> :
		std::type_identity<t_simple_targeted_expression_dialog<k_script_numeric_player_number, t_script_player_target>> {};
	template <> struct t_expression_dialog_class<k_script_numeric_plus> :
		std::type_identity<t_binary_number<k_script_numeric_plus>> {};
	template <> struct t_expression_dialog_class<k_script_numeric_random> : std::type_identity<t_random_number_dialog> {};
	template <> struct t_expression_dialog_class<k_script_numeric_remainder> :
		std::type_identity<t_binary_number<k_script_numeric_remainder>> {};
	template <> struct t_expression_dialog_class<k_script_numeric_times> :
		std::type_identity<t_binary_number<k_script_numeric_times>> {};
	template <> struct t_expression_dialog_class<k_script_numeric_total_creatures_in_army> :
		std::type_identity<t_simple_targeted_expression_dialog<k_script_numeric_total_creatures_in_army, t_script_army_target>> {};
	template <> struct t_expression_dialog_class<k_script_numeric_total_heroes_in_army> :
		std::type_identity<t_simple_targeted_expression_dialog<k_script_numeric_total_heroes_in_army, t_script_army_target>> {};
	template <> struct t_expression_dialog_class<k_script_numeric_variable> :
		std::type_identity<t_variable_dialog<k_script_numeric_variable>> {};

	template <> struct t_expression_dialog_class<k_script_boolean_and> :
		std::type_identity<t_binary_condition<k_script_boolean_and>> {};
	template <> struct t_expression_dialog_class<k_script_boolean_army_has_alignment> :
		std::type_identity<t_targeted_alignment_boolean_expression_dialog<k_script_boolean_army_has_alignment, t_script_army_target>> {};
	template <> struct t_expression_dialog_class<k_script_boolean_army_has_hero> :
		std::type_identity<t_targeted_specific_hero_boolean_expression_dialog<k_script_boolean_army_has_hero, t_script_army_target>> {};
	template <> struct t_expression_dialog_class<k_script_boolean_can_give_skill> :
		std::type_identity<t_can_give_skill_dialog> {};
	template <> struct t_expression_dialog_class<k_script_boolean_equals> :
		std::type_identity<t_binary_number<k_script_boolean_equals>> {};
	template <> struct t_expression_dialog_class<k_script_boolean_greater_than> :
		std::type_identity<t_binary_number<k_script_boolean_greater_than>> {};
	template <> struct t_expression_dialog_class<k_script_boolean_greater_than_or_equals> :
		std::type_identity<t_binary_number<k_script_boolean_greater_than_or_equals>> {};
	template <> struct t_expression_dialog_class<k_script_boolean_has_artifact> : std::type_identity<t_has_artifact_dialog> {};
	template <> struct t_expression_dialog_class<k_script_boolean_hero_is_dead> :
		std::type_identity<t_specific_hero_boolean_expression_dialog<k_script_boolean_hero_is_dead>> {};
	template <> struct t_expression_dialog_class<k_script_boolean_hero_is_imprisoned> :
		std::type_identity<t_specific_hero_boolean_expression_dialog<k_script_boolean_hero_is_imprisoned>> {};
	template <> struct t_expression_dialog_class<k_script_boolean_less_than> :
		std::type_identity<t_binary_number<k_script_boolean_less_than>> {};
	template <> struct t_expression_dialog_class<k_script_boolean_less_than_or_equals> :
		std::type_identity<t_binary_number<k_script_boolean_less_than_or_equals>> {};
	template <> struct t_expression_dialog_class<k_script_boolean_not> :
		std::type_identity<t_unary_expression_dialog<k_script_boolean_not, t_editor_script_boolean_expression>> {};
	template <> struct t_expression_dialog_class<k_script_boolean_or> :
		std::type_identity<t_binary_condition<k_script_boolean_or>> {};
	template <> struct t_expression_dialog_class<k_script_boolean_player_is_alignment> :
		std::type_identity<t_targeted_alignment_boolean_expression_dialog<k_script_boolean_player_is_alignment, t_script_player_target>> {};
	template <> struct t_expression_dialog_class<k_script_boolean_player_is_color> :
		std::type_identity<t_player_is_color_dialog> {};
	template <> struct t_expression_dialog_class<k_script_boolean_player_is_computer> :
		std::type_identity<t_simple_targeted_expression_dialog<k_script_boolean_player_is_computer, t_script_player_target>> {};
	template <> struct t_expression_dialog_class<k_script_boolean_player_is_eliminated> :
		std::type_identity<t_simple_targeted_expression_dialog<k_script_boolean_player_is_eliminated, t_script_player_target>> {};
	template <> struct t_expression_dialog_class<k_script_boolean_player_is_human> :
		std::type_identity<t_simple_targeted_expression_dialog<k_script_boolean_player_is_human, t_script_player_target>> {};
	template <> struct t_expression_dialog_class<k_script_boolean_player_owns_hero> :
		std::type_identity<t_targeted_specific_hero_boolean_expression_dialog<k_script_boolean_player_owns_hero, t_script_player_target>> {};
	template <> struct t_expression_dialog_class<k_script_boolean_player_owns_town> :
		std::type_identity<t_player_owns_town_dialog> {};
	template <> struct t_expression_dialog_class<k_script_boolean_variable> :
		std::type_identity<t_variable_dialog<k_script_boolean_variable>> {};

	template <class t_expression>
	using t_expression_dialog_ptr = std::unique_ptr<t_expression_dialog<t_expression>>;

	template <auto k_type>
	t_expression_dialog_ptr<t_expression_of<k_type>> create_dialog_of(t_script_context where, t_edit_script_context_info const& context,
	                                                                  t_expression_of<k_type> const* expression)
	{
		using t_dialog = typename t_expression_dialog_class<k_type>::type;

		return std::make_unique<t_dialog>(where, context, static_cast<t_subtype_of<k_type> const*>(expression));
	}

	// The fields of a kind, for an expression of that kind or for a new one.
	template <class t_expression, class t_type = typename t_expression_traits<t_expression>::t_type>
	t_expression_dialog_ptr<t_expression> create_expression_dialog(t_type type, t_script_context where,
	                                                               t_edit_script_context_info const& context,
	                                                               t_expression const* expression)
	{
		static constexpr auto k_creators = []<i32... k_types>(std::integer_sequence<i32, k_types...>) {
			return std::array{ &create_dialog_of<t_type(k_types)>... };
		}(std::make_integer_sequence<i32, t_expression_traits<t_expression>::k_count>());

		return k_creators.at(type)(where, context, expression);
	}

	template <class t_expression>
	class t_expression_pane : public editor::t_script_pane<t_expression>
	{
		using t_type = typename t_expression_traits<t_expression>::t_type;

	public:
		t_expression_pane(t_expression const& expression, t_script_context where, t_edit_script_context_info const& context)
			: editor::t_script_pane<t_expression>(t_expression_traits<t_expression>::k_pane), m_where(where), m_context(context),
			  m_type(expression.get_type()), m_dialog(create_expression_dialog<t_expression>(m_type, where, context, &expression))
		{
			this->onSelect(IDC_EXPRESSION_TYPE, &t_expression_pane::on_type_changed);
		}

		void onInit() override
		{
			auto& types = this->template get<Combo>(IDC_EXPRESSION_TYPE);
			auto& frame = this->control(IDC_PANE);

			for (i32 i = 0; i < t_expression_traits<t_expression>::k_count; ++i)
				if (available(t_type(i), m_where))
					offer(types, name_of(t_type(i)), i);
			types.select(types.itemWith(m_type));
			replace_dialog(frame, *m_dialog);
			frame.remove();
		}

		bool apply() override { return m_dialog->apply(); }
		std::unique_ptr<t_expression> value() const override { return m_dialog->get_expression(); }

	private:
		t_script_context m_where;
		t_edit_script_context_info const& m_context;
		t_type m_type;
		std::unique_ptr<t_expression_dialog<t_expression>> m_dialog;

		void replace_dialog(Control const& previous, Dialog& dialog)
		{
			dialog.create(*this);
			dialog.setRect(previous.rect());
			dialog.placeAfter(previous);
		}

		void on_type_changed()
		{
			auto type = t_type(this->template get<Combo>(IDC_EXPRESSION_TYPE).selectedData(m_type));

			if (type == m_type)
				return;
			auto dialog = create_expression_dialog<t_expression>(type, m_where, m_context, nullptr);

			replace_dialog(*m_dialog, *dialog);
			m_dialog = std::move(dialog);
			m_type = type;
		}
	};

	template <class t_expression>
	class t_create_expression_dialog : public Dialog
	{
	public:
		t_create_expression_dialog(t_expression const& expression, t_script_context where, t_edit_script_context_info const& context)
			: Dialog(t_expression_traits<t_expression>::k_dialog), pane(expression, where, context)
		{
			editor::translate_dialog(*this);
		}

		void onInit() override { editor::place_panel(*this, IDC_PANE, pane); }

		void onOK() override
		{
			if (pane.apply())
				Dialog::onOK();
		}

		t_expression_pane<t_expression> pane;
	};

	template <class t_expression>
	bool edit(std::unique_ptr<t_expression>& expression, t_script_context where, t_edit_script_context_info const& context)
	{
		t_create_expression_dialog<t_expression> dialog(*expression, where, context);

		if (dialog.run() != IDOK)
			return false;
		auto accepted = dialog.pane.value();

		if (*accepted == *expression)
			return false;
		expression = std::move(accepted);
		return true;
	}
}

std::unique_ptr<editor::t_condition_pane> editor::condition_pane(t_editor_script_boolean_expression const& condition,
                                                                t_script_context where, t_edit_script_context_info const& context)
{
	return std::make_unique<t_expression_pane<t_editor_script_boolean_expression>>(condition, where, context);
}

bool editor::edit_expression(std::unique_ptr<t_editor_script_boolean_expression>& condition, t_script_context where,
                             t_edit_script_context_info const& context)
{
	return edit(condition, where, context);
}

bool editor::edit_expression(std::unique_ptr<t_editor_script_numeric_expression>& number, t_script_context where,
                             t_edit_script_context_info const& context)
{
	return edit(number, where, context);
}
