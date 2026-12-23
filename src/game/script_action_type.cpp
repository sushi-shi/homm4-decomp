#include "precompiled.h"

#include "script_action_type.h"

#include "enum_operators.h"
#include "string_insensitive_compare.h"
#include "va.h"

#include <assert.h>
#include <map>

namespace
{

typedef std::string const                                                        t_keyword_table[k_script_action_type_count];
typedef std::map<std::string, t_script_action_type, t_string_insensitive_less> t_type_map;

// The words in the order of the enumeration.
VA(0x0081bb00, 0x862)
t_keyword_table& get_keyword_table()
{
	DATA(0x00ac3288)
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
	DATA(0x00ac3270)
	static t_type_map s_type_map;
	DATA(0x00ac35e9)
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

	DATA(0x00ac3264)
	static t_keyword_table& s_table = get_keyword_table();

	return s_table[type];
}

VA(0x0081c660, 0x7c)
t_script_action_type get_script_action_type(std::string const& keyword)
{
	DATA(0x00ac325c)
	static t_type_map const&   s_map = get_type_map();
	t_type_map::const_iterator type = s_map.find(keyword);

	if (type == s_map.end())
		return static_cast<t_script_action_type>(-1);
	return type->second;
}
