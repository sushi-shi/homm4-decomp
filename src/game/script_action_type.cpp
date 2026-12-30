#include "precompiled.h"

#include "script_action_type.h"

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

	typedef std::string const                                                        t_keyword_table[k_script_action_type_count];
	typedef std::map<std::string, t_script_action_type, t_string_insensitive_less> t_type_map;

	// The words in the order of the enumeration.
	VA(0x0081bb00, 0x862)
	t_keyword_table& get_keyword_table()
	{
		DATA_AT(0x00ac3288)
		static t_keyword_table s_keyword_table =
		{
			"build",
			"change_owner",
			"clear_lc_text",
			"clear_l_msg",
			"clear_vc_text",
			"clear_v_msg",
			"combat",
			"if",
			"dec_mana",
			"dec_damage",
			"dec_luck",
			"dec_max_hp",
			"dec_max_mana",
			"dec_morale",
			"dec_pop",
			"dec_speed",
			"detonate",
			"disable_vc",
			"text",
			"enable_vc",
			"give_artifact",
			"give_creature",
			"give_material",
			"give_skill",
			"give_spell",
			"inc_move",
			"inc_mana",
			"inc_damage",
			"inc_exp",
			"inc_level",
			"inc_luck",
			"inc_max_hp",
			"inc_max_mana",
			"inc_morale",
			"inc_pop",
			"inc_skill",
			"inc_speed",
			"no_op",
			"lose",
			"ask",
			"rem_event",
			"rem_this",
			"seq",
			"set_bool",
			"set_lc_text",
			"set_l_msg",
			"set_num",
			"set_vc_text",
			"set_v_msg",
			"rem_artifact",
			"take_creature",
			"take_material",
			"gosub",
			"win",
		};

		return s_keyword_table;
	}

	VA(0x0081c390, 0x189)
	t_type_map const& get_type_map()
	{
		DATA_AT(0x00ac3270)
		static t_type_map s_type_map;
		DATA_AT(0x00ac35e9)
		static bool s_is_initialized = false;

		if (!s_is_initialized)
		{
			t_keyword_table&     table = get_keyword_table();
			t_script_action_type type;

			for (type = k_script_build_building; type < k_script_action_type_count; enum_incr(type))
				s_type_map.insert(std::make_pair(table[type], type));
			s_is_initialized = true;
		}
		return s_type_map;
	}
} // namespace

VA(0x0081c630, 0x2e)
std::string const& get_keyword(t_script_action_type type)
{
	assert(type >= 0 && type < k_script_action_type_count);

	DATA_AT(0x00ac3264)
	static t_keyword_table& k_keyword_table = get_keyword_table();

	return k_keyword_table[type];
}

// No such keyword. The name is ours.
static t_script_action_type const k_script_action_none = static_cast<t_script_action_type>(-1);

VA(0x0081c660, 0x7c)
t_script_action_type get_script_action_type(std::string const& keyword)
{
	DATA_AT(0x00ac325c)
	static t_type_map const&   k_type_map = get_type_map();
	t_type_map::const_iterator type = k_type_map.find(keyword);

	if (type == k_type_map.end())
		return k_script_action_none;
	return type->second;
}

// Dead in retail (never called).
bool available(t_script_action_type type, t_script_context context)
{
	assert(type >= 0 && type < k_script_action_type_count);
	assert(context >= 0 && context < k_script_context_count);

	switch (type)
	{
	case k_script_decrease_luck:
	case k_script_decrease_morale:
	case k_script_give_artifacts:
	case k_script_increase_luck:
	case k_script_increase_morale:
	case k_script_take_artifacts:
	{
		static t_script_context const k_hero_or_army_contexts[] =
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
		static std::bitset<k_script_context_count> const k_context_mask =
		    build_script_context_mask(k_hero_or_army_contexts, ELEMENTS_OF(k_hero_or_army_contexts));

		return k_context_mask[context];
	}
	case k_script_decrease_cur_spell_points:
	case k_script_decrease_damage:
	case k_script_decrease_max_hit_points:
	case k_script_decrease_max_spell_points:
	case k_script_decrease_speed:
	case k_script_give_skill:
	case k_script_give_spell:
	case k_script_increase_cur_spell_points:
	case k_script_increase_damage:
	case k_script_increase_experience:
	case k_script_increase_experience_level:
	case k_script_increase_max_hit_points:
	case k_script_increase_max_spell_points:
	case k_script_increase_skill:
	case k_script_increase_speed:
	{
		static t_script_context const k_hero_contexts[] =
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
		static std::bitset<k_script_context_count> const k_context_mask =
		    build_script_context_mask(k_hero_contexts, ELEMENTS_OF(k_hero_contexts));

		return k_context_mask[context];
	}
	case k_script_build_building:
	case k_script_decrease_population:
	case k_script_increase_population:
	{
		static t_script_context const k_town_contexts[] =
		{
			k_script_context_town,
			k_script_context_town_and_enemy,
			k_script_context_town_and_visitor,
		};
		static std::bitset<k_script_context_count> const k_context_mask =
		    build_script_context_mask(k_town_contexts, ELEMENTS_OF(k_town_contexts));

		return k_context_mask[context];
	}
	case k_script_change_owner:
	{
		static t_script_context const k_owner_contexts[] =
		{
			k_script_context_town,
			k_script_context_town_and_enemy,
			k_script_context_army,
			k_script_context_army_and_enemy,
			k_script_context_owned_object,
			k_script_context_garrison,
			k_script_context_garrison_and_enemy,
		};
		static std::bitset<k_script_context_count> const k_context_mask =
		    build_script_context_mask(k_owner_contexts, ELEMENTS_OF(k_owner_contexts));

		return k_context_mask[context];
	}
	case k_script_give_creatures:
	case k_script_increase_cur_movement:
	case k_script_take_creatures:
	{
		static t_script_context const k_army_contexts[] =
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
		static std::bitset<k_script_context_count> const k_context_mask =
		    build_script_context_mask(k_army_contexts, ELEMENTS_OF(k_army_contexts));

		return k_context_mask[context];
	}
	case k_script_combat:
	{
		static t_script_context const k_combat_contexts[] =
		{
			k_script_context_hero,
			k_script_context_town,
			k_script_context_town_and_visitor,
			k_script_context_adv_object,
			k_script_context_seers_hut,
			k_script_context_quest_guard,
			k_script_context_quest_gate,
			k_script_context_army,
			k_script_context_garrison,
			k_script_context_garrison_and_visitor,
		};
		static std::bitset<k_script_context_count> const k_context_mask =
		    build_script_context_mask(k_combat_contexts, ELEMENTS_OF(k_combat_contexts));

		return k_context_mask[context];
	}
	case k_script_remove_this_adv_object:
		return context == k_script_context_adv_object;
	default:
		return true;
	}
}
