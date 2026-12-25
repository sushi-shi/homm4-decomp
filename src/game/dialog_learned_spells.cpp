// A hero has learned spells with a new skill. A player at another computer gets the news as a message.
#include "precompiled.h"

#include "hero_messages.h"

#include "basic_dialog.h"
#include "external_string.h"
#include "hero.h"
#include "hero_keyword_replacer.h"
#include "network_manager.h"
#include "network_message.h"
#include "player.h"
#include "skill_properties.h"
#include "streambuf_operators.h"

#include <iostream>

#include "va.h"

DATA(0x00ab9340)
static t_external_string const k_text_learned_spells("hero_learned_spell.misc");

VA(0x006bef30, 0x27b)
void show_learned_spells(t_window* window, t_hero* hero, t_skill const& skill, std::vector<t_spell> const& spells)
{
	t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(window);
	std::string                   text;
	t_hero_keyword_replacer       replacer;
	int                           i;

	replacer.add_hero(hero);
	dialog->add_creature(*hero, false);
	for (i = 0; i < spells.size(); i++)
	{
		dialog->add_spell(spells[i], false);
		replacer.add_spell(hero, spells[i], 0);
	}
	replacer.add_keyword("%skill_name", get_name(skill));
	text = replacer(k_text_learned_spells);
	dialog->set_text(text, k_justify_center);
	dialog->add_ok_button();
	dialog->open(false);
	dialog->run_modal(false);
}

VA(0x006bf1b0, 0x1eb)
void send_learned_spells(t_player* player, t_hero* hero, t_skill const& skill, std::vector<t_spell> const& spells)
{
	try
	{
		t_counted_ptr<t_network_message> message = new t_network_message(k_message_learned_spells);

		if (hero->write(*message) && write(*message, skill))
		{
			put<unsigned short>(*message, spells.size());
			for (int i = 0; i < spells.size(); i++)
				put<short>(*message, spells[i]);
			get_network_manager()->send(player->get_network_id(), message, false, true);
		}
	}
	catch (std::exception& error)
	{
	}
}

VA(0x006bf3a0, 0x196)
void receive_learned_spells(t_window* window, std::streambuf& stream)
{
	try
	{
		t_counted_ptr<t_hero> hero = new t_hero;
		t_skill               skill;
		std::vector<t_spell>  spells;

		if (hero->read(stream) && read(stream, skill))
		{
			for (unsigned short count = get<unsigned short>(stream); count != 0; count--)
				spells.push_back(t_spell(get<short>(stream)));
			show_learned_spells(window, hero.get(), skill, spells);
		}
	}
	catch (std::exception& error)
	{
	}
}
