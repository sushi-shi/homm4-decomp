// A hero gets a new class: shows it, and sends it to the player at another computer.
#include "precompiled.h"

#include "hero_messages.h"

#include "debug_message.h"

#include "player.h"
#include "adventure_sounds.h"
#include "basic_dialog.h"
#include "combat_model_window.h"
#include "external_string.h"
#include "format_string.h"
#include "hero.h"
#include "music.h"
#include "network_manager.h"
#include "replace_keywords.h"
#include "sound.h"
#include "sound_configurations.h"
#include "va.h"

namespace
{
	DATA(0x00ac0240)
	t_external_string const k_text_new_class("hero_new_class_text.misc");
}

VA(0x007ad090, 0x503)
void show_new_class(t_hero* hero)
{
	std::string     text;
	t_screen_rect   rect(0, 0, 280, 280);
	t_basic_dialog* dialog = new t_basic_dialog(0);

	text = k_text_new_class;
	text = replace_keywords(text, "%hero_name", hero->get_name(false), "%level", format_string("%i", hero->get_level()),
	                        "%hero_class", hero->get_class_name());
	text += "\n\n";
	text += hero->get_class_description();
	dialog->set_text(text);

	t_combat_model_window* model_window = new t_combat_model_window(rect, dialog, *hero);

	dialog->add_display_window(model_window, "");
	dialog->add_ok_button();
	dialog->open();

	t_sound_cache music = get_music_playing();

	stop_music();
	get_dialog_sound(k_dialog_sound_new_class)->play(get_sound_volume());
	dialog->run_modal();
	play_music(music);
}

VA(0x007ad5a0, 0x160)
void send_new_class(t_player* player, t_hero* hero)
{
	try
	{
		t_counted_ptr<t_network_message> message = new t_network_message(k_message_new_class);

		if (!hero->write(*message))
			return;
		if (!get_network_manager()->send(player->get_network_id(), message))
			return;
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
	}
}

VA(0x007ad700, 0xce)
void receive_new_class(std::streambuf& stream)
{
	try
	{
		t_counted_ptr<t_hero> hero = new t_hero;

		if (!hero->read(stream))
			return;
		show_new_class(hero.get());
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
	}
}
