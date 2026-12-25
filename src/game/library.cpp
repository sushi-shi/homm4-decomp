#include "precompiled.h"

#include "library.h"

#include "ai_value.h"
#include "object_registration.h"

#include "va.h"

namespace
{
	int const k_price = 2000;
	int const k_subtype = 4;

	DATA(0x00abde30)
	t_object_registration<t_library> const k_registration(k_adv_object_school, k_subtype);
}

VA(0x0075ba60, 0xd1)
t_library::t_library(std::string const& model_name)
	: t_war_institute(get_skill_set(true, true, true, false), model_name)
{
}

VA(0x0075bbd0, 0x5b)
float t_library::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	if (!player_can_afford(&army, k_price))
		return 0.0f;
	return (ai_average_of_upgradable_skill_value(k_price, k_skill_healing, k_skill_summoning, &army, this)
	        + ai_average_of_upgradable_skill_value(k_price, k_skill_life, k_skill_nature, &army, this)) * 0.5f;
}

VA(0x0075bc30, 0x46)
float t_library::ai_value_to_hero(t_hero const* hero, t_creature_array const* army) const
{
	return (ai_average_of_upgradable_skill_value(hero, k_price, k_skill_healing, k_skill_summoning, army, this)
	        + ai_average_of_upgradable_skill_value(hero, k_price, k_skill_life, k_skill_nature, army, this)) * 0.5f;
}
