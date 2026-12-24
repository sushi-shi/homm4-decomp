#include "precompiled.h"

#include "show_enemy_charm_result.h"

#include "basic_dialog.h"
#include "counted_ptr.h"
#include "creature_array.h"
#include "creature_stack.h"
#include "external_string.h"
#include "hero.h"
#include "hero_keyword_replacer.h"
#include "network_manager.h"
#include "network_message.h"
#include "player.h"
#include "streambuf_operators.h"
#include "va.h"

DATA(0x00aba698)
static t_external_string const k_enemy_charm_result_title("enemy_charm_result_title");
DATA(0x00aba680)
static t_external_string const k_enemy_charm_result("enemy_charm_result");
DATA(0x00aba668)
static t_external_string const k_enemy_diplomacy_result_title("enemy_diplomacy_result_title");
DATA(0x00aba650)
static t_external_string const k_enemy_diplomacy_result("enemy_diplomacy_result");

VA(0x00711c40, 0x202)
void show_enemy_charm_result(t_player* player, bool is_charm, t_hero* hero, t_creature_array& creatures, t_window* window)
{
	if (player == 0 || player->is_computer())
		return;
	if (player->is_local())
	{
		show_enemy_charm_result(is_charm, hero, creatures, window);
		return;
	}

	t_counted_ptr<t_network_message> message = new t_network_message(k_message_enemy_charm_result);

	put(*message, is_charm);
	if (!hero->write(*message))
		return;
	if (!creatures.write(*message))
		return;
	if (!get_network_manager()->send(player->get_network_id(), message, false, true))
		return;
}

VA(0x00711e50, 0x1f8)
void show_enemy_charm_result(bool is_charm, t_hero* hero, t_creature_array const& creatures, t_window* window)
{
	t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(window);
	t_hero_keyword_replacer       replacer;

	replacer.add_hero(hero);
	if (is_charm)
	{
		dialog->set_title(k_enemy_charm_result_title);
		dialog->set_text(replacer(k_enemy_charm_result), k_justify_center);
	}
	else
	{
		dialog->set_title(k_enemy_diplomacy_result_title);
		dialog->set_text(replacer(k_enemy_diplomacy_result), k_justify_center);
	}
	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		if (creatures[i].get_number() > 0)
			dialog->add_creature(creatures[i].get_creature_type(), -creatures[i].get_number(), false);
	}
	dialog->add_ok_button();
	dialog->open(false);
	dialog->run_modal(false);
}
