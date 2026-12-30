#include "precompiled.h"

#include "adv_mercenary_camp.h"

#include "ai_value.h"
#include "basic_dialog.h"
#include "creature_array.h"
#include "hero.h"
#include "object_registration.h"
#include "replace_keywords.h"

namespace
{
	t_object_registration<t_adv_mercenary_camp> const k_registration(k_adv_object_mercenary_camp);
}

t_adv_mercenary_camp::t_adv_mercenary_camp(std::string const& model_name)
	: t_single_use_object(model_name)
{
}

std::string t_adv_mercenary_camp::add_icons(t_basic_dialog* dialog, std::string const& text, std::vector<t_hero*> const& heroes)
{
	dialog->add_speed(1);
	return replace_keywords(text, "%speed", "1");
}

void t_adv_mercenary_camp::visit(t_hero* hero)
{
	hero->add_bonus(k_stat_speed, 1);
}

float t_adv_mercenary_camp::ai_value(t_adventure_ai const& ai, t_creature_array const& army, i32 move_cost) const
{
	float value = 0;
	i32   i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_creature_stack const* stack = &army[i];
		t_hero const*           hero = stack->get_const_hero();

		if (hero == NULL || hero->has_visited(*this))
			continue;
		value += ai_value_of_additional_speed(stack, 1) * 1.5f;
	}
	return value;
}
