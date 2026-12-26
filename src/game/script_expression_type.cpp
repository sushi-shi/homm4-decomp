#include "precompiled.h"

#include "script_expression_type.h"

#include "elements_of.h"
#include "enum_operators.h"
#include "string_insensitive_compare.h"

#include <assert.h>
#include <bitset>
#include <map>

namespace
{
	// One bit for each context of a list. Only available() uses it.
	std::bitset<k_script_context_count> build_script_context_mask(t_script_context const* contexts, unsigned int count)
	{
		std::bitset<k_script_context_count> mask;

		while (count > 0)
		{
			t_script_context context = *contexts++;

			assert(context >= 0 && context < k_script_context_count);
			assert(!mask.test(context));
			mask.set(context);
			count--;
		}
		return mask;
	}

	// The words in the order of the enumerations.
	typedef std::string const t_numeric_keyword_table[k_script_numeric_expression_type_count];
	typedef std::map<std::string, t_script_numeric_expression_type, t_string_insensitive_less> t_numeric_type_map;

	VA(0x00828000, 0x3e6)
	t_numeric_keyword_table& get_numeric_keyword_table()
	{
		DATA_AT(0x00ac3888)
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
		DATA_AT(0x00ac3870)
		static t_numeric_type_map s_numeric_type_map;
		DATA_AT(0x00ac39d9)
		static bool s_numeric_map_is_initialized = false;

		if (!s_numeric_map_is_initialized)
		{
			t_numeric_keyword_table&         table = get_numeric_keyword_table();
			t_script_numeric_expression_type type;

			for (type = k_script_numeric_creatures_in_army; type < k_script_numeric_expression_type_count; enum_incr(type))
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
		DATA_AT(0x00ac36e8)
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
		DATA_AT(0x00ac36d0)
		static t_boolean_type_map s_boolean_type_map;
		DATA_AT(0x00ac39da)
		static bool s_boolean_map_is_initialized = false;

		if (!s_boolean_map_is_initialized)
		{
			t_boolean_keyword_table&         table = get_boolean_keyword_table();
			t_script_boolean_expression_type type;

			for (type = k_script_boolean_and; type < k_script_boolean_expression_type_count; enum_incr(type))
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

	DATA_AT(0x00ac36c8)
	static t_numeric_keyword_table& s_numeric_table = get_numeric_keyword_table();

	return s_numeric_table[type];
}

VA(0x00828dd0, 0x7c)
t_script_numeric_expression_type get_script_numeric_expression_type(std::string const& keyword)
{
	DATA_AT(0x00ac36c0)
	static t_numeric_type_map const&   s_numeric_map = get_numeric_type_map();
	t_numeric_type_map::const_iterator type = s_numeric_map.find(keyword);

	if (type == s_numeric_map.end())
		return static_cast<t_script_numeric_expression_type>(-1);
	return type->second;
}

// Dead in retail (never called).
bool available(t_script_numeric_expression_type type, t_script_context context)
{
	assert(type >= 0 && type < k_script_numeric_expression_type_count);

	switch (type)
	{
	case k_script_numeric_creatures_in_army:
	case k_script_numeric_hero_experience_level:
	case k_script_numeric_hero_skill_mastery:
	case k_script_numeric_total_creatures_in_army:
	case k_script_numeric_total_heroes_in_army:
	{
		static t_script_context const k_contexts[] =
		{
			k_script_context_hero,
			k_script_context_hero_and_enemy,
			k_script_context_town,
			k_script_context_town_and_enemy,
			k_script_context_town_and_visitor,
			k_script_context_adv_object,
			k_script_context_seers_hut,
			k_script_context_quest_guard,
			k_script_context_quest_gate,
			k_script_context_army,
			k_script_context_army_and_enemy,
			k_script_context_garrison,
			k_script_context_garrison_and_enemy,
			k_script_context_garrison_and_visitor,
		};
		static std::bitset<k_script_context_count> const k_contexts_mask =
		    build_script_context_mask(k_contexts, ELEMENTS_OF(k_contexts));

		return k_contexts_mask[context];
	}
	default:
		return true;
	}
}

VA(0x00828e50, 0x2e)
std::string const& get_keyword(t_script_boolean_expression_type type)
{
	assert(type >= 0 && type < k_script_boolean_expression_type_count);

	DATA_AT(0x00ac36b0)
	static t_boolean_keyword_table& s_boolean_table = get_boolean_keyword_table();

	return s_boolean_table[type];
}

VA(0x00828e80, 0x7c)
t_script_boolean_expression_type get_script_boolean_expression_type(std::string const& keyword)
{
	DATA_AT(0x00ac36a8)
	static t_boolean_type_map const&   s_boolean_map = get_boolean_type_map();
	t_boolean_type_map::const_iterator type = s_boolean_map.find(keyword);

	if (type == s_boolean_map.end())
		return static_cast<t_script_boolean_expression_type>(-1);
	return type->second;
}

// Dead in retail (never called).
bool available(t_script_boolean_expression_type type, t_script_context context)
{
	assert(type >= 0 && type < k_script_boolean_expression_type_count);

	switch (type)
	{
	case k_script_boolean_army_has_alignment:
	case k_script_boolean_army_has_hero:
	case k_script_boolean_can_give_skill:
	{
		static t_script_context const k_contexts[] =
		{
			k_script_context_hero,
			k_script_context_hero_and_enemy,
			k_script_context_town,
			k_script_context_town_and_enemy,
			k_script_context_town_and_visitor,
			k_script_context_adv_object,
			k_script_context_seers_hut,
			k_script_context_quest_guard,
			k_script_context_quest_gate,
			k_script_context_army,
			k_script_context_army_and_enemy,
			k_script_context_garrison,
			k_script_context_garrison_and_enemy,
			k_script_context_garrison_and_visitor,
		};
		static std::bitset<k_script_context_count> const k_contexts_mask =
		    build_script_context_mask(k_contexts, ELEMENTS_OF(k_contexts));

		return k_contexts_mask[context];
	}
	default:
		return true;
	}
}
