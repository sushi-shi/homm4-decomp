#include "precompiled.h"

#include "adv_tavern.h"

#include "adv_object_model.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_sounds.h"
#include "army.h"
#include "basic_dialog.h"
#include "creature_array.h"
#include "hero.h"
#include "hero_class_properties.h"
#include "hire_hero_dialog.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"

namespace
{
	DATA_AT(0x00a97f14)
	t_object_registration<t_adv_tavern> const k_registration(k_adv_object_tavern);
}

VA(0x00470430, 0x11c)
t_adv_tavern::t_adv_tavern(std::string const& model_name)
	: t_stationary_adventure_object(model_name)
{
	m_is_empty = false;
	m_day_count = 0;
}

VA(0x004705e0, 0x731)
void t_adv_tavern::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                    t_adventure_frame* frame)
{
	t_counted_ptr<t_hire_hero_dialog> dialog;
	t_player*                         player = army->get_owner();
	int                               costs[k_hero_class_basic_count];
	int                               gold = player->get_funds()[k_gold];

	get_hero_hiring_cost(k_town_none, costs);
	if (m_is_empty)
	{
		std::string     text;
		t_basic_dialog* message = new t_basic_dialog(NULL);

		text = get_text("empty");
		message->set_text(text);
		message->add_ok_button();
		message->open(get_dialog_bottom(point));

		t_sound_cache music = get_music_playing();

		stop_music();
		get_dialog_sound(k_dialog_sound_tavern)->play(get_sound_volume());
		message->run_modal();
		play_music(music);
		return;
	}
	if (!army->get_creatures().can_add_hero())
	{
		std::string     text;
		t_basic_dialog* message = new t_basic_dialog(NULL);

		text = get_text("denied");
		message->set_text(text);
		message->add_ok_button();
		message->open(get_dialog_bottom(point));

		t_sound_cache music = get_music_playing();

		stop_music();
		get_dialog_sound(k_dialog_sound_tavern)->play(get_sound_volume());
		message->run_modal();
		play_music(music);
		return;
	}
	dialog = new t_hire_hero_dialog(costs, gold, *get_map(), frame, frame);
	if (!dialog->run_modal())
		return;

	t_default_hero default_hero = dialog->get_data();
	t_hero*        hero = get_map()->create_hero(default_hero, get_alignment(default_hero.hero_class));

	player->spend(k_gold, costs[default_hero.hero_class]);
	army->get_creatures().add(hero, t_creature_array::k_any_slot);
	frame->update();
	m_is_empty = true;
}

// Retail bug: the week counts from the day on which the last hero came, not from the day on which a
// player hired that hero. So a tavern that has stood for a week without a guest has another hero
// the next morning. A tavern in a town begins its week with the hiring.
VA(0x00470df0, 0x1a)
void t_adv_tavern::process_new_day()
{
	if (m_is_empty && m_day_count >= k_days_in_week)
	{
		m_is_empty = false;
		m_day_count = 0;
	}
	else
		m_day_count++;
}

VA(0x00470e10, 0x71)
bool t_adv_tavern::write(std::streambuf& stream) const
{
	put<bool>(stream, m_is_empty);
	put<unsigned char>(stream, m_day_count);
	return true;
}

VA(0x00470e90, 0x7f)
bool t_adv_tavern::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	m_is_empty = get<bool>(stream);
	m_day_count = get<unsigned char>(stream);
	return true;
}
