#include "precompiled.h"

#include "resurrect_heroes.h"

#include "basic_dialog.h"
#include "creature_array.h"
#include "hero.h"
#include "player.h"

#include "replace_keywords.h"

VA(0x00803660, 0x2f3)
void resurrect_heroes(t_creature_array& army, std::string const& text, t_window* window)
{
	std::vector<t_hero*> heroes;
	int                  i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero* hero = army[i].get_hero();

		if (hero == NULL)
			continue;
		hero->set_wounds(0);
		if (!hero->is_dead())
			continue;
		hero->set_dead(false);
		hero->set_wounds(0);
		heroes.push_back(hero);
	}
	if (heroes.empty())
		return;
	if (army.get_owner() == NULL || army.get_owner()->is_computer() || window == NULL || !army.get_owner()->is_local())
		return;

	t_counted_ptr<t_basic_dialog> dialog;
	std::string                   message;

	dialog = new t_basic_dialog(NULL);
	message = replace_keywords(text, heroes);
	for (i = 0; i < heroes.size(); i++)
		dialog->add_creature_icon(*heroes[i], heroes[i]->get_name(false), heroes[i]->get_name(false));
	dialog->set_text(message);
	dialog->add_ok_button();
	dialog->open();
	dialog->run_modal();
}
