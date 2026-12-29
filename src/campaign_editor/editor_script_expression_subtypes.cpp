#include "stdafx.h"

#include "editor_script_expression_values.h"

#include <algorithm>
#include <ctype.h>
#include <map>

#include "campaign_editor_strings.h"
#include "creature_traits.h"
#include "editor_script_expression_factory.h"
#include "editor_script_target_names.h"
#include "external_string.h"
#include "format_string.h"
#include "material_names.h"
#include "replace_keywords.h"
#include "skill_properties.h"
#include "string_insensitive_compare.h"
#include "town_properties.h"

// Each factory registers one kind and constructs the factory for the next kind.
//
// Evidence: the two initializers start at zero. The constructors install nine tables at
// a time, in reverse order after the call for the next nine. The destructors unwind groups
// of five in the opposite direction.
namespace
{
	template <t_script_numeric_expression_type t_type>
	class t_numeric_expression_subtype_factory : private t_editor_script_numeric_expression_factory
	{
	public:
		t_numeric_expression_subtype_factory();

		virtual std::auto_ptr<t_editor_script_numeric_expression> read(std::streambuf& stream, int version) const;

	private:
		t_numeric_expression_subtype_factory<static_cast<t_script_numeric_expression_type>(t_type + 1)> m_next;
	};

	template <t_script_numeric_expression_type t_type>
	t_numeric_expression_subtype_factory<t_type>::t_numeric_expression_subtype_factory()
		: t_editor_script_numeric_expression_factory(t_type)
	{
	}

	template <t_script_numeric_expression_type t_type>
	std::auto_ptr<t_editor_script_numeric_expression>
	t_numeric_expression_subtype_factory<t_type>::read(std::streambuf& stream, int version) const
	{
		typedef typename t_editor_script_numeric_expression_class<t_type>::t_class t_class;

		try
		{
			return std::auto_ptr<t_editor_script_numeric_expression>(new t_class(stream, version));
		}
		catch (t_failed_to_read_expression const&)
		{
		}

		return std::auto_ptr<t_editor_script_numeric_expression>(NULL);
	}

	template <>
	class t_numeric_expression_subtype_factory<k_script_numeric_expression_type_count>
	{
	};

	t_numeric_expression_subtype_factory<k_script_numeric_creatures_in_army> g_numeric_factories;

	template <t_script_boolean_expression_type t_type>
	class t_boolean_expression_subtype_factory : private t_editor_script_boolean_expression_factory
	{
	public:
		t_boolean_expression_subtype_factory();

		virtual std::auto_ptr<t_editor_script_boolean_expression> read(std::streambuf& stream, int version) const;

	private:
		t_boolean_expression_subtype_factory<static_cast<t_script_boolean_expression_type>(t_type + 1)> m_next;
	};

	template <t_script_boolean_expression_type t_type>
	t_boolean_expression_subtype_factory<t_type>::t_boolean_expression_subtype_factory()
		: t_editor_script_boolean_expression_factory(t_type)
	{
	}

	template <t_script_boolean_expression_type t_type>
	std::auto_ptr<t_editor_script_boolean_expression>
	t_boolean_expression_subtype_factory<t_type>::read(std::streambuf& stream, int version) const
	{
		typedef typename t_editor_script_boolean_expression_class<t_type>::t_class t_class;

		try
		{
			return std::auto_ptr<t_editor_script_boolean_expression>(new t_class(stream, version));
		}
		catch (t_failed_to_read_expression const&)
		{
		}

		return std::auto_ptr<t_editor_script_boolean_expression>(NULL);
	}

	template <>
	class t_boolean_expression_subtype_factory<k_script_boolean_expression_type_count>
	{
	};

	t_boolean_expression_subtype_factory<k_script_boolean_and> g_boolean_factories;
}

char const* t_failed_to_read_expression::what() const
{
	return "";
}

namespace
{
	VA(0x005a8600, 0x1b4)
	std::string parenthesize(std::string const& text)
	{
		std::string result;

		result.reserve(text.size() + 2);
		result += '(';
		result += text;
		result += ')';
		return result;
	}

	VA(0x005a87c0, 0x1b4)
	std::string quote(std::string const& text)
	{
		std::string result;

		result.reserve(text.size() + 2);
		result += '\'';
		result += text;
		result += '\'';
		return result;
	}

	VA(0x005a8980, 0x1b4)
	std::string bracket(std::string const& text)
	{
		std::string result;

		result.reserve(text.size() + 2);
		result += '[';
		result += text;
		result += ']';
		return result;
	}

	VA(0x005a8b40, 0x247)
	std::string describe_logical(t_script_boolean_expression_type type, std::string const& op,
	                             t_editor_script_boolean_expression const& left, t_editor_script_boolean_expression const& right)
	{
		std::string result;

		left.get_description().swap(result);
		if (left.is_binary_logical() && left.get_type() != type)
			parenthesize(result).swap(result);
		result += ' ';
		result += op;
		result += ' ';

		std::string operand;

		right.get_description().swap(operand);
		if (right.is_binary_logical() && right.get_type() != type)
			parenthesize(operand).swap(operand);
		result += operand;
		return result;
	}

	VA(0x005a8d90, 0x18b)
	std::string describe_relational(std::string const& op,
	                                t_editor_script_numeric_expression const& left, t_editor_script_numeric_expression const& right)
	{
		std::string result;

		left.get_description().swap(result);
		result += ' ';
		result += op;
		result += ' ';
		result += right.get_description();
		return result;
	}

	// Retail bug: The description of a - (b + c) reads a - b + c.
	//
	// Evidence: 0x5ab510 passes both operands to 0x5a8f20. The multiplicative helper
	// at 0x5a90d0 adds parentheses around a sum or difference on the right.
	VA(0x005a8f20, 0x1ad)
	std::string describe_additive(std::string const& op,
	                              t_editor_script_numeric_expression const& left, t_editor_script_numeric_expression const& right)
	{
		std::string result;

		left.get_description().swap(result);
		result += ' ';
		result += op;
		result += ' ';

		std::string operand;

		right.get_description().swap(operand);
		result += operand;
		return result;
	}

	VA(0x005a90d0, 0x239)
	std::string describe_multiplicative(std::string const& op,
	                                    t_editor_script_numeric_expression const& left, t_editor_script_numeric_expression const& right)
	{
		std::string result;

		left.get_description().swap(result);
		if (left.is_additive())
			parenthesize(result).swap(result);
		result += ' ';
		result += op;
		result += ' ';

		std::string operand;

		right.get_description().swap(operand);
		if (right.is_additive() || right.is_multiplicative())
			parenthesize(operand).swap(operand);
		result += operand;
		return result;
	}
}

VA(0x005a9310, 0x1f6)
std::string get_description(t_editor_script_boolean_expression const& expression)
{
	typedef std::map<t_script_boolean_expression_type, t_external_string const*> t_table;

	static t_table table;
	static bool    initialized = false;

	if (!initialized)
	{
		static t_table::value_type const k_names[] = {
			t_table::value_type(k_script_boolean_true, &k_script_true_description_str),
			t_table::value_type(k_script_boolean_false, &k_script_false_description_str),
		};

		table.insert(k_names, k_names + sizeof(k_names) / sizeof(k_names[0]));
		initialized = true;
	}

	t_table::const_iterator entry = table.find(expression.get_type());

	return *entry->second;
}

VA(0x005a9620, 0x19)
std::string get_description(t_editor_script_boolean_variable const& expression)
{
	return quote(expression.get_name());
}

VA(0x005a9640, 0x3e)
std::string get_description(t_editor_script_binary_logical_expression<k_script_boolean_and> const& expression)
{
	return describe_logical(k_script_boolean_and, k_script_and_description_str,
	                        expression.get_left_subexpression(), expression.get_right_subexpression());
}

VA(0x005a9680, 0x41)
std::string get_description(t_editor_script_binary_logical_expression<k_script_boolean_or> const& expression)
{
	return describe_logical(k_script_boolean_or, k_script_or_description_str,
	                        expression.get_left_subexpression(), expression.get_right_subexpression());
}

VA(0x005a96d0, 0x1d4)
std::string get_description(t_editor_script_unary_logical_expression<k_script_boolean_not> const& expression)
{
	std::string result = k_script_not_description_str;

	result += ' ';

	t_editor_script_boolean_expression const& operand = expression.get_subexpression();
	std::string text;

	operand.get_description().swap(text);
	if (operand.is_binary_logical())
		parenthesize(text).swap(text);
	result += text;
	return result;
}

VA(0x005a98b0, 0xa9)
std::string get_description(t_editor_script_relational_expression<k_script_boolean_equals> const& expression)
{
	return describe_relational("=",
	                           expression.get_left_subexpression(), expression.get_right_subexpression());
}

VA(0x005a9960, 0xa9)
std::string get_description(t_editor_script_relational_expression<k_script_boolean_less_than> const& expression)
{
	return describe_relational("<",
	                           expression.get_left_subexpression(), expression.get_right_subexpression());
}

VA(0x005a9a10, 0xa9)
std::string get_description(t_editor_script_relational_expression<k_script_boolean_greater_than> const& expression)
{
	return describe_relational(">",
	                           expression.get_left_subexpression(), expression.get_right_subexpression());
}

VA(0x005a9ac0, 0xa9)
std::string get_description(
	t_editor_script_relational_expression<k_script_boolean_less_than_or_equals> const& expression)
{
	return describe_relational("<=",
	                           expression.get_left_subexpression(), expression.get_right_subexpression());
}

VA(0x005a9b70, 0xa9)
std::string get_description(
	t_editor_script_relational_expression<k_script_boolean_greater_than_or_equals> const& expression)
{
	return describe_relational(">=",
	                           expression.get_left_subexpression(), expression.get_right_subexpression());
}

VA(0x005a9c20, 0x212)
std::string get_description(t_editor_script_can_give_skill const& expression)
{
	return replace_keywords(k_script_can_give_skill_description_fmt_str,
	                        "%skill", get_name(t_skill(expression.get_skill_type(), expression.get_mastery())),
	                        "%target", get_target_name(expression.get_target()));
}

VA(0x005a9e40, 0xff)
std::string get_description(
	t_editor_script_simple_player_boolean_expression<k_script_boolean_player_is_computer> const& expression)
{
	return replace_keywords(k_script_player_is_computer_description_fmt_str,
	                        "%player", get_target_name(expression.get_target()));
}

VA(0x005a9f40, 0xff)
std::string get_description(
	t_editor_script_simple_player_boolean_expression<k_script_boolean_player_is_eliminated> const& expression)
{
	return replace_keywords(k_script_player_is_eliminated_description_fmt_str,
	                        "%player", get_target_name(expression.get_target()));
}

VA(0x005aa040, 0xff)
std::string get_description(
	t_editor_script_simple_player_boolean_expression<k_script_boolean_player_is_human> const& expression)
{
	return replace_keywords(k_script_player_is_human_description_fmt_str,
	                        "%player", get_target_name(expression.get_target()));
}

VA(0x005aa140, 0x203)
std::string get_description(
	t_editor_script_targeted_alignment_boolean_expression<k_script_boolean_player_is_alignment, t_script_player_target> const& expression)
{
	return replace_keywords(k_script_player_is_alignment_description_fmt_str,
	                        "%player", get_target_name(expression.get_target()),
	                        "%alignment", get_alignment_name(expression.get_alignment()));
}

VA(0x005aa350, 0x203)
std::string get_description(t_editor_script_player_is_color const& expression)
{
	return replace_keywords(k_script_player_is_color_description_fmt_str,
	                        "%player", get_target_name(expression.get_target()),
	                        "%color", get_player_color_name(expression.get_color()));
}

VA(0x005aa560, 0x1d0)
std::string get_description(
	t_editor_script_targeted_specific_hero_boolean_expression<k_script_boolean_player_owns_hero, t_script_player_target> const& expression)
{
	return replace_keywords(k_script_player_owns_hero_description_fmt_str,
	                        "%player", get_target_name(expression.get_target()),
	                        "%hero_name", expression.get_hero_name());
}

VA(0x005aa730, 0x1d0)
std::string get_description(t_editor_script_player_owns_town const& expression)
{
	return replace_keywords(k_script_player_owns_town_description_fmt_str,
	                        "%player", get_target_name(expression.get_target()),
	                        "%town_name", expression.get_town_name());
}

VA(0x005aa900, 0xec)
std::string get_description(
	t_editor_script_specific_hero_boolean_expression<k_script_boolean_hero_is_dead> const& expression)
{
	return replace_keywords(k_script_hero_is_dead_description_fmt_str,
	                        "%hero_name", expression.get_hero_name());
}

VA(0x005aa9f0, 0xec)
std::string get_description(
	t_editor_script_specific_hero_boolean_expression<k_script_boolean_hero_is_imprisoned> const& expression)
{
	return replace_keywords(k_script_hero_is_imprisoned_description_fmt_str,
	                        "%hero_name", expression.get_hero_name());
}

VA(0x005aaae0, 0x2a3)
std::string get_description(t_editor_script_has_artifact const& expression)
{
	std::string target = expression.is_player_target() ? get_target_name(expression.get_player_target())
	                                                   : get_target_name(expression.get_stack_target());

	return replace_keywords(k_script_has_artifact_description_fmt_str,
	                        "%target", target,
	                        "%artifact", expression.get_artifact().get_name());
}

VA(0x005aad90, 0x203)
std::string get_description(
	t_editor_script_targeted_alignment_boolean_expression<k_script_boolean_army_has_alignment, t_script_army_target> const& expression)
{
	return replace_keywords(k_script_army_has_alignment_description_fmt_str,
	                        "%target", get_target_name(expression.get_target()),
	                        "%alignment", get_alignment_name(expression.get_alignment()));
}

VA(0x005aafa0, 0x1d0)
std::string get_description(
	t_editor_script_targeted_specific_hero_boolean_expression<k_script_boolean_army_has_hero, t_script_army_target> const& expression)
{
	return replace_keywords(k_script_army_has_hero_description_fmt_str,
	                        "%target", get_target_name(expression.get_target()),
	                        "%hero_name", expression.get_hero_name());
}

VA(0x005ab170, 0x17b)
std::string get_description(t_editor_script_numeric_expression const& expression)
{
	typedef std::map<t_script_numeric_expression_type, t_external_string const*> t_table;

	static t_table table;
	static bool    initialized = false;

	if (!initialized)
	{
		static t_table::value_type const k_names[] = {
			t_table::value_type(k_script_numeric_day, &k_script_day_description_str),
			t_table::value_type(k_script_numeric_day_of_week, &k_script_day_of_week_description_str),
			t_table::value_type(k_script_numeric_week, &k_script_week_description_str),
			t_table::value_type(k_script_numeric_week_of_month, &k_script_week_of_month_description_str),
			t_table::value_type(k_script_numeric_month, &k_script_month_description_str),
		};

		table.insert(k_names, k_names + sizeof(k_names) / sizeof(k_names[0]));
		initialized = true;
	}
	return bracket(*table.find(expression.get_type())->second);
}

// Evidence: LINK made one function of this and the one for a Boolean variable.
std::string get_description(t_editor_script_numeric_variable const& expression)
{
	return quote(expression.get_name());
}

VA(0x005ab400, 0x23)
std::string get_description(t_editor_script_numeric_literal const& expression)
{
	return format_string("%i", expression.get_value());
}

VA(0x005ab430, 0xd7)
std::string get_description(t_editor_script_additive_expression<k_script_numeric_plus> const& expression)
{
	return describe_additive("+",
	                         expression.get_left_subexpression(), expression.get_right_subexpression());
}

VA(0x005ab510, 0xd7)
std::string get_description(t_editor_script_additive_expression<k_script_numeric_minus> const& expression)
{
	return describe_additive("-",
	                         expression.get_left_subexpression(), expression.get_right_subexpression());
}

VA(0x005ab5f0, 0xd7)
std::string get_description(t_editor_script_multiplicative_expression<k_script_numeric_times> const& expression)
{
	return describe_multiplicative("*",
	                               expression.get_left_subexpression(), expression.get_right_subexpression());
}

VA(0x005ab6d0, 0xd7)
std::string get_description(t_editor_script_multiplicative_expression<k_script_numeric_divided_by> const& expression)
{
	return describe_multiplicative("/",
	                               expression.get_left_subexpression(), expression.get_right_subexpression());
}

VA(0x005ab7b0, 0x3c)
std::string get_description(t_editor_script_multiplicative_expression<k_script_numeric_remainder> const& expression)
{
	return describe_multiplicative(k_script_remainder_description_str,
	                               expression.get_left_subexpression(), expression.get_right_subexpression());
}

VA(0x005ab7f0, 0x1ce)
std::string get_description(t_editor_script_unary_arithmetic_expression<k_script_numeric_negate> const& expression)
{
	std::string result = "-";
	t_editor_script_numeric_expression const& operand = expression.get_subexpression();
	std::string text;

	operand.get_description().swap(text);
	if (operand.is_additive() || operand.is_multiplicative())
		parenthesize(text).swap(text);
	result += text;
	return result;
}

VA(0x005ab9c0, 0x22d)
std::string get_description(t_editor_script_random_number const& expression)
{
	return bracket(replace_keywords(k_script_random_number_description_fmt_str,
	                                "%min_value", format_string("%i", expression.get_min_value()),
	                                "%max_value", format_string("%i", expression.get_max_value())));
}

VA(0x005abbf0, 0x221)
std::string get_description(t_editor_script_creatures_in_army const& expression)
{
	return bracket(replace_keywords(k_script_creatures_in_army_description_fmt_str,
	                                "%creature_type", get_creature_name(expression.get_creature_type(), 2, false, false),
	                                "%target", get_target_name(expression.get_target())));
}

VA(0x005abe20, 0x171)
std::string get_description(
	t_editor_script_targeted_numeric_expression<k_script_numeric_hero_experience_level, t_script_hero_target> const& expression)
{
	return bracket(replace_keywords(k_script_hero_experience_level_description_fmt_str,
	                                "%target", get_target_name(expression.get_target())));
}

VA(0x005abfa0, 0x216)
std::string get_description(t_editor_script_hero_skill_mastery const& expression)
{
	return bracket(replace_keywords(k_script_hero_skill_mastery_description_fmt_str,
	                                "%target", get_target_name(expression.get_target()),
	                                "%skill_type", get_name(expression.get_skill_type())));
}

VA(0x005ac1c0, 0x1f7)
std::string get_description(t_editor_script_material_quantity const& expression)
{
	return bracket(replace_keywords(k_script_material_quantity_description_fmt_str,
	                                "%player", get_target_name(expression.get_target()),
	                                "%material", get_material_name(expression.get_material())));
}

VA(0x005ac3c0, 0x171)
std::string get_description(
	t_editor_script_targeted_numeric_expression<k_script_numeric_total_creatures_in_army, t_script_army_target> const& expression)
{
	return bracket(replace_keywords(k_script_total_creatures_in_army_description_fmt_str,
	                                "%target", get_target_name(expression.get_target())));
}

VA(0x005ac540, 0x171)
std::string get_description(
	t_editor_script_targeted_numeric_expression<k_script_numeric_total_heroes_in_army, t_script_army_target> const& expression)
{
	return bracket(replace_keywords(k_script_total_heroes_in_army_description_fmt_str,
	                                "%target", get_target_name(expression.get_target())));
}

VA(0x005ac6c0, 0x171)
std::string get_description(
	t_editor_script_targeted_numeric_expression<k_script_numeric_player_number, t_script_player_target> const& expression)
{
	return bracket(replace_keywords(k_script_player_number_description_fmt_str,
	                                "%target", get_target_name(expression.get_target())));
}

VA(0x005ac840, 0x21)
bool is_variable_name_char(char ch)
{
	return isalnum(ch) || ch == '_';
}

namespace
{
	bool is_invalid_variable_name_char(char ch)
	{
		return !is_variable_name_char(ch);
	}
}

VA(0x005ac870, 0x57)
bool is_valid_variable_name(std::string const& name)
{
	return !name.empty()
	    && std::find_if(name.begin(), name.end(), is_invalid_variable_name_char) == name.end();
}

t_editor_script_numeric_variable::t_editor_script_numeric_variable(std::streambuf& stream, int version)
{
	if (!read_string16(stream, m_name))
		throw t_failed_to_read_expression();
}

bool t_editor_script_numeric_variable::write_data(std::streambuf& stream) const
{
	return write_string16(stream, m_name);
}

t_editor_script_boolean_variable::t_editor_script_boolean_variable(std::streambuf& stream, int version)
{
	if (!read_string16(stream, m_name))
		throw t_failed_to_read_expression();
}

bool t_editor_script_boolean_variable::write_data(std::streambuf& stream) const
{
	return write_string16(stream, m_name);
}

VA(0x005ac8f0, 0x9f)
t_editor_script_numeric_literal::t_editor_script_numeric_literal(std::streambuf& stream, int version)
{
	try
	{
		m_value = get<int>(stream);
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_failed_to_read_expression();
	}
}

VA(0x005ac990, 0x8e)
bool t_editor_script_numeric_literal::write_data(std::streambuf& stream) const
{
	try
	{
		put<long>(stream, m_value);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x005aca20, 0x11b)
t_editor_script_random_number::t_editor_script_random_number(std::streambuf& stream, int version)
{
	try
	{
		m_min_value = get<int>(stream);
		if (m_min_value < 0)
			throw t_failed_to_read_expression();
		m_max_value = get<int>(stream);
		if (m_max_value < m_min_value)
			throw t_failed_to_read_expression();
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_failed_to_read_expression();
	}
}

VA(0x005acb40, 0xc7)
bool t_editor_script_random_number::write_data(std::streambuf& stream) const
{
	try
	{
		put<long>(stream, m_min_value);
		put<long>(stream, m_max_value);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x005acc10, 0x128)
t_editor_script_creatures_in_army::t_editor_script_creatures_in_army(std::streambuf& stream, int version)
{
	try
	{
		if (!read_script_target_from_map(stream, version, m_target))
			throw t_failed_to_read_expression();
		m_creature_type = static_cast<t_creature_type>(get<unsigned short>(stream));
		if (m_creature_type < k_creature_air_elemental || m_creature_type >= k_creature_count)
			throw t_failed_to_read_expression();
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_failed_to_read_expression();
	}
}

VA(0x005acd40, 0xc8)
bool t_editor_script_creatures_in_army::write_data(std::streambuf& stream) const
{
	try
	{
		put<unsigned char>(stream, get_target());
		put<unsigned short>(stream, m_creature_type);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x005ace10, 0x128)
t_editor_script_hero_skill_mastery::t_editor_script_hero_skill_mastery(std::streambuf& stream, int version)
{
	try
	{
		if (!read_script_target_from_map(stream, version, m_target))
			throw t_failed_to_read_expression();
		m_skill_type = static_cast<t_skill_type>(get<unsigned char>(stream));
		if (m_skill_type < k_skill_tactics || m_skill_type >= k_skill_type_count)
			throw t_failed_to_read_expression();
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_failed_to_read_expression();
	}
}

VA(0x005acf40, 0xc7)
bool t_editor_script_hero_skill_mastery::write_data(std::streambuf& stream) const
{
	try
	{
		put<unsigned char>(stream, get_target());
		put<unsigned char>(stream, m_skill_type);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x005ad010, 0x143)
t_editor_script_material_quantity::t_editor_script_material_quantity(std::streambuf& stream, int version)
{
	try
	{
		if (!read_script_target_from_map(stream, version, m_target))
			throw t_failed_to_read_expression();
		m_material = static_cast<t_material>(get<unsigned char>(stream));
		if (m_material < k_gold || m_material >= k_material_count)
			throw t_failed_to_read_expression();
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_failed_to_read_expression();
	}
}

VA(0x005ad160, 0xc7)
bool t_editor_script_material_quantity::write_data(std::streambuf& stream) const
{
	try
	{
		put<unsigned char>(stream, get_target());
		put<unsigned char>(stream, m_material);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x005ad230, 0x11)
bool operator==(t_editor_script_numeric_variable const& left, t_editor_script_numeric_variable const& right)
{
	return string_insensitive_compare(left.get_name(), right.get_name()) == 0;
}

bool operator==(t_editor_script_boolean_variable const& left, t_editor_script_boolean_variable const& right)
{
	return string_insensitive_compare(left.get_name(), right.get_name()) == 0;
}

VA(0x005ad250, 0x17f)
t_editor_script_can_give_skill::t_editor_script_can_give_skill(std::streambuf& stream, int version)
{
	try
	{
		if (!read_script_target_from_map(stream, version, m_target))
			throw t_failed_to_read_expression();
		m_skill_type = static_cast<t_skill_type>(get<unsigned char>(stream));
		if (m_skill_type < k_skill_tactics || m_skill_type >= k_skill_type_count)
			throw t_failed_to_read_expression();
		m_mastery = static_cast<t_skill_mastery>(get<unsigned char>(stream));
		if (m_mastery < k_mastery_basic || m_mastery >= k_skill_mastery_count)
			throw t_failed_to_read_expression();
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_failed_to_read_expression();
	}
}

VA(0x005ad3d0, 0xfc)
bool t_editor_script_can_give_skill::write_data(std::streambuf& stream) const
{
	try
	{
		put<unsigned char>(stream, get_target());
		put<unsigned char>(stream, m_skill_type);
		put<unsigned char>(stream, m_mastery);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x005ad4d0, 0x143)
t_editor_script_player_is_color::t_editor_script_player_is_color(std::streambuf& stream, int version)
{
	try
	{
		if (!read_script_target_from_map(stream, version, m_target))
			throw t_failed_to_read_expression();
		m_color = static_cast<t_player_color>(get<unsigned char>(stream));
		if (m_color < k_player_red || m_color >= k_player_color_count)
			throw t_failed_to_read_expression();
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_failed_to_read_expression();
	}
}

VA(0x005ad620, 0xc7)
bool t_editor_script_player_is_color::write_data(std::streambuf& stream) const
{
	try
	{
		put<unsigned char>(stream, get_target());
		put<unsigned char>(stream, m_color);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x005ad6f0, 0x10b)
t_editor_script_player_owns_town::t_editor_script_player_owns_town(std::streambuf& stream, int version)
{
	try
	{
		if (!read_script_target_from_map(stream, version, m_target)
		    || !read_string16(stream, m_town_name) || m_town_name.empty())
			throw t_failed_to_read_expression();
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_failed_to_read_expression();
	}
}

VA(0x005ad800, 0xf)
void t_editor_script_player_owns_town::export_text(std::ostream& stream) const
{
	::export_text(stream, m_town_name);
}

VA(0x005ad810, 0x3)
bool t_editor_script_player_owns_town::has_text() const
{
	return true;
}

VA(0x005ad820, 0xd5)
void t_editor_script_player_owns_town::import_text(std::istream& stream)
{
	try
	{
		::import_text(stream).swap(m_town_name);
	}
	catch (t_import_text_error const&)
	{
		typedef t_typed_import_text_error<t_editor_script_boolean_expression, t_import_text_error> t_base_error;

		throw t_typed_import_text_error<t_editor_script_player_owns_town, t_base_error>();
	}
}

VA(0x005ada70, 0xd4)
bool t_editor_script_player_owns_town::write_data(std::streambuf& stream) const
{
	try
	{
		put<unsigned char>(stream, get_target());
		if (!write_string16(stream, m_town_name))
			return false;
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x005adb50, 0x196)
t_editor_script_has_artifact::t_editor_script_has_artifact(std::streambuf& stream, int version)
{
	try
	{
		m_is_player_target = get<unsigned char>(stream) != 0;
		if (!(m_is_player_target ? read_script_target_from_map(stream, version, m_target.player)
		                         : read_script_target_from_map(stream, version, m_target.stack)))
			throw t_failed_to_read_expression();
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_failed_to_read_expression();
	}

	m_artifact = read_artifact(stream);
	if (m_artifact.get() == NULL)
		throw t_failed_to_read_expression();
}

VA(0x005adcf0, 0x10f)
bool t_editor_script_has_artifact::write_data(std::streambuf& stream) const
{
	try
	{
		put<unsigned char>(stream, m_is_player_target);
		if (m_is_player_target)
			put<unsigned char>(stream, get_player_target());
		else
			put<unsigned char>(stream, get_stack_target());
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return write_artifact(stream, *m_artifact);
}

VA(0x005ade00, 0x37)
bool operator==(t_editor_script_has_artifact const& left, t_editor_script_has_artifact const& right)
{
	if (left.is_player_target())
	{
		if (!right.is_player_target() || left.get_player_target() != right.get_player_target())
			return false;
	}
	else if (right.is_player_target() || left.get_stack_target() != right.get_stack_target())
		return false;
	return left.get_artifact() == right.get_artifact();
}
