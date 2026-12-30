#include "precompiled.h"

#include "academy.h"

#include "ai_value.h"
#include "army.h"
#include "basic_dialog.h"
#include "hero.h"
#include "object_registration.h"
#include "player.h"
#include "replace_keywords.h"

namespace
{
	int const k_experience = 1000;

	t_object_registration<t_academy> const k_registration(k_adv_object_academy);
}

t_academy::t_academy(std::string const& model_name)
	: t_single_use_object(model_name)
{
}

bool t_academy::are_all_heroes_ineligible(t_army* army) const
{
	t_creature_array& creatures = army->get_creatures();
	bool              has_heroes = false;
	t_player*         player = army->get_owner();
	bool              has_learner = false;
	int               i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero* hero = creatures[i].get_hero();

		if (hero == NULL)
			continue;
		has_heroes = true;
		if (!hero->can_add_experience(player))
			continue;
		has_learner = true;
	}
	if (!has_heroes)
		return false;
	return !has_learner;
}

std::string t_academy::add_icons(t_basic_dialog* dialog, std::string const& text, std::vector<t_hero*> const& heroes)
{
	dialog->add_experience(k_experience);
	return replace_keywords(text, "%experience", "1000");
}

void t_academy::visit(t_hero* hero)
{
	hero->add_experience(k_experience);
}

float t_academy::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	float result = 0.0f;
	int   i;
	int   experience = k_experience;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_creature_stack const& stack = army[i];
		t_hero const*           hero = stack.get_const_hero();

		if (hero != NULL && !hero->has_visited(*this) && hero->can_add_experience(army.get_owner()))
			result += ai_value_of_xp(&army, experience);
	}
	return result;
}
