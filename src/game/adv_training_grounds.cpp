#include "precompiled.h"

#include "adv_training_grounds.h"

#include "ai_value.h"
#include "army.h"
#include "basic_dialog.h"
#include "hero.h"
#include "object_registration.h"
#include "replace_keywords.h"
#include "va.h"

namespace
{
	int const k_bonus = 3;

	DATA(0x00a97f60)
	t_object_registration<t_adv_training_grounds> const k_registration(k_adv_object_training_grounds);
}

VA(0x00474420, 0x157)
t_adv_training_grounds::t_adv_training_grounds(std::string const& model_name)
	: t_single_use_object(model_name)
{
}

VA(0x00474610, 0x149)
std::string t_adv_training_grounds::add_icons(t_basic_dialog* dialog, std::string const& text,
                                              std::vector<t_hero*> const& heroes)
{
	dialog->add_attack(k_bonus);
	return replace_keywords(text, "%damage", "+3");
}

VA(0x00474760, 0xb)
void t_adv_training_grounds::visit(t_hero* hero)
{
	hero->add_bonus(k_stat_attack, k_bonus);
}

VA(0x00474770, 0x5d)
float t_adv_training_grounds::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	float result = 0.0f;
	int   i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_creature_stack const& stack = army[i];
		t_hero const*           hero = stack.get_const_hero();

		if (hero == 0 || hero->has_visited(*this))
			continue;
		result += ai_value_of_additional_damage(&stack, 1, 2);
	}
	return result;
}
