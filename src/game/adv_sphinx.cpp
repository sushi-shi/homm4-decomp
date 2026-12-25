#include "precompiled.h"

#include "adv_sphinx.h"

#include "ai_value.h"
#include "army.h"
#include "basic_dialog.h"
#include "creature_array.h"
#include "hero.h"
#include "keyword_replacer.h"
#include "object_registration.h"
#include "replace_keywords.h"
#include "va.h"

namespace
{
	int const k_sphinx_experience = 500;

	DATA(0x00a97ef0)
	t_object_registration<t_adv_sphinx> const k_registration(k_adv_object_sphinx);
}

VA(0x0046e0f0, 0x157)
t_adv_sphinx::t_adv_sphinx(std::string const& model_name)
	: t_single_use_object(model_name)
{
}

bool t_adv_sphinx::are_all_heroes_ineligible(t_army* army) const
{
	t_creature_array& creatures = army->get_creatures();
	bool              has_heroes = false;
	t_player*         player = army->get_owner();
	bool              has_learner = false;
	int               i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero* hero = creatures[i].get_hero();

		if (hero == 0)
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

VA(0x0046e2e0, 0x187)
std::string t_adv_sphinx::add_icons(t_basic_dialog* dialog, std::string const& text, std::vector<t_hero*> const& heroes)
{
	int i;

	for (i = heroes.size() - 1; i >= 0; i--)
		dialog->add_experience(heroes[i]->get_sphinx_count() * k_sphinx_experience, heroes[i]);
	return replace_keywords(text, "%experience", "500");
}

VA(0x0046e470, 0x2e)
void t_adv_sphinx::visit(t_hero* hero)
{
	hero->visit_sphinx();
	hero->add_experience(hero->get_sphinx_count() * k_sphinx_experience);
}

// Retail bug: the count does not have this sphinx in it yet, so a hero's first sphinx is worth
// nothing to the computer, and each later one 500 too little.
VA(0x0046e4a0, 0x85)
float t_adv_sphinx::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	float value = 0;
	int   i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_creature_stack const* stack = &army[i];
		t_hero const*           hero = stack->get_const_hero();

		if (hero != 0 && !hero->has_visited(*this))
		{
			float experience = hero->get_sphinx_count() * k_sphinx_experience;

			value += ai_value_of_xp(&army, experience);
		}
	}
	return value;
}
