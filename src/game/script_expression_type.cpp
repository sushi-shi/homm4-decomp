#include "precompiled.h"

#include "script_expression_type.h"

#include "enum_operators.h"
#include "string_insensitive_compare.h"
#include "va.h"

#include <assert.h>
#include <map>

namespace
{

// The words in the order of the enumerations.
typedef std::string const t_numeric_keyword_table[k_script_numeric_expression_type_count];
typedef std::map<std::string, t_script_numeric_expression_type, t_string_insensitive_less> t_numeric_type_map;

VA(0x00828000, 0x3e6)
t_numeric_keyword_table& get_numeric_keyword_table()
{
	DATA(0x00ac3888)
	static t_numeric_keyword_table s_numeric_keyword_table =
	{
		"creatures",
		"day",
		"dow",
		"/",
		"exp_level",
		"mastery",
		"lit",
		"materials",
		"-",
		"month",
		"neg",
		"player",
		"+",
		"rand",
		"%",
		"*",
		"total_creatures",
		"total_heroes",
		"var",
		"week",
		"wom",
	};

	return s_numeric_keyword_table;
}

VA(0x00828410, 0x189)
t_numeric_type_map const& get_numeric_type_map()
{
	DATA(0x00ac3870)
	static t_numeric_type_map s_numeric_type_map;
	DATA(0x00ac39d9)
	static bool s_numeric_map_is_initialized = false;

	if (!s_numeric_map_is_initialized)
	{
		t_numeric_keyword_table&          table = get_numeric_keyword_table();
		t_script_numeric_expression_type type;

		for (type = k_expression_creatures_in_army; type < k_script_numeric_expression_type_count; enum_incr(type))
			s_numeric_type_map.insert(std::make_pair(table[type], type));
		s_numeric_map_is_initialized = true;
	}
	return s_numeric_type_map;
}

typedef std::string const t_boolean_keyword_table[k_script_boolean_expression_type_count];
typedef std::map<std::string, t_script_boolean_expression_type, t_string_insensitive_less> t_boolean_type_map;

VA(0x008286b0, 0x422)
t_boolean_keyword_table& get_boolean_keyword_table()
{
	DATA(0x00ac36e8)
	static t_boolean_keyword_table s_boolean_keyword_table =
	{
		"and",
		"has_alignment",
		"has_hero",
		"give_skill?",
		"==",
		"false",
		">",
		">=",
		"has_artifact",
		"is_dead",
		"is_imprisoned",
		"<",
		"<=",
		"not",
		"or",
		"is_alignment",
		"is_color",
		"is_computer",
		"is_eliminated",
		"is_human",
		"owns_hero",
		"owns_town",
		"true",
		"var",
	};

	return s_boolean_keyword_table;
}

VA(0x00828b00, 0x189)
t_boolean_type_map const& get_boolean_type_map()
{
	DATA(0x00ac36d0)
	static t_boolean_type_map s_boolean_type_map;
	DATA(0x00ac39da)
	static bool s_boolean_map_is_initialized = false;

	if (!s_boolean_map_is_initialized)
	{
		t_boolean_keyword_table&          table = get_boolean_keyword_table();
		t_script_boolean_expression_type type;

		for (type = k_expression_and; type < k_script_boolean_expression_type_count; enum_incr(type))
			s_boolean_type_map.insert(std::make_pair(table[type], type));
		s_boolean_map_is_initialized = true;
	}
	return s_boolean_type_map;
}

} // namespace

VA(0x00828da0, 0x2e)
std::string const& get_keyword(t_script_numeric_expression_type type)
{
	assert(type >= 0 && type < k_script_numeric_expression_type_count);

	DATA(0x00ac36c8)
	static t_numeric_keyword_table& s_numeric_table = get_numeric_keyword_table();

	return s_numeric_table[type];
}

VA(0x00828dd0, 0x7c)
t_script_numeric_expression_type get_script_numeric_expression_type(std::string const& keyword)
{
	DATA(0x00ac36c0)
	static t_numeric_type_map const&   s_numeric_map = get_numeric_type_map();
	t_numeric_type_map::const_iterator type = s_numeric_map.find(keyword);

	if (type == s_numeric_map.end())
		return static_cast<t_script_numeric_expression_type>(-1);
	return type->second;
}

VA(0x00828e50, 0x2e)
std::string const& get_keyword(t_script_boolean_expression_type type)
{
	assert(type >= 0 && type < k_script_boolean_expression_type_count);

	DATA(0x00ac36b0)
	static t_boolean_keyword_table& s_boolean_table = get_boolean_keyword_table();

	return s_boolean_table[type];
}

VA(0x00828e80, 0x7c)
t_script_boolean_expression_type get_script_boolean_expression_type(std::string const& keyword)
{
	DATA(0x00ac36a8)
	static t_boolean_type_map const&   s_boolean_map = get_boolean_type_map();
	t_boolean_type_map::const_iterator type = s_boolean_map.find(keyword);

	if (type == s_boolean_map.end())
		return static_cast<t_script_boolean_expression_type>(-1);
	return type->second;
}
