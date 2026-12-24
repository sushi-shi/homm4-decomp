#include "precompiled.h"

#include "resurrect_heroes.h"

#include "basic_dialog.h"
#include "creature_array.h"
#include "hero.h"
#include "hero_keyword_replacer.h"
#include "player.h"

#include "va.h"

VA(0x00803660, 0x2f3)
void resurrect_heroes(t_creature_array& army, std::string const& text, t_window* window)
{
	std::vector<t_hero*> heroes;
	int                  i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero* hero = army[i].get_hero();

		if (hero == 0)
			continue;
		hero->set_wounds(0);
		if (!hero->is_dead())
			continue;
		hero->set_dead(false);
		hero->set_wounds(0);
		heroes.push_back(hero);
	}
	if (heroes.size() == 0)
		return;
	if (army.get_owner() == 0 || army.get_owner()->is_computer() || window == 0 || !army.get_owner()->is_local())
		return;

	t_counted_ptr<t_basic_dialog> dialog;
	std::string                   message;

	dialog = new t_basic_dialog(0);
	message = replace_keywords(text, heroes);
	for (i = 0; i < heroes.size(); i++)
		dialog->add_creature_icon(*heroes[i], heroes[i]->get_name(false, -1), heroes[i]->get_name(false, -1));
	dialog->set_text(message, k_justify_center);
	dialog->add_ok_button();
	dialog->open(false);
	dialog->run_modal(false);
}
