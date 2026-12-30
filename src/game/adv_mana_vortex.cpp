#include "precompiled.h"

#include "adv_mana_vortex.h"

#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_sounds.h"
#include "army.h"
#include "creature_array.h"
#include "dialog_mana_vortex.h"
#include "external_string.h"
#include "hero.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "simple_dialog.h"
#include "single_use_object.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"

namespace
{
	int const k_days_until_full = 7;
	int const k_version = 1;
	int const k_mana_vortex_subtype = 5; // the last keyword of get_mana_recharger_properties()

	DATA_AT(0x00a8f08c)
	t_object_registration<t_adv_mana_vortex> k_registration(k_adv_object_mana_recharger, k_mana_vortex_subtype);
}

VA(0x00445a40, 0x118)
t_adv_mana_vortex::t_adv_mana_vortex(std::string const& model_name)
	: t_stationary_adventure_object(model_name)
{
	m_days_left = 0;
}

VA(0x00445bf0, 0xa71)
void t_adv_mana_vortex::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                         t_adventure_frame* frame)
{
	t_creature_array& creatures = army->get_creatures();
	t_creature_array  hero_array; // those that can get spell points
	bool              has_hero = false;
	bool              can_gain = false;
	bool              all_dead = true;
	t_sound_cache     music = get_music_playing();

	stop_music();
	get_dialog_sound(k_dialog_sound_mana)->play(get_sound_volume());
	if (m_days_left > 0)
	{
		std::string text;

		text = get_text("help_empty");
		ok_dialog(text, get_dialog_bottom(point));
		play_music(music);
		return;
	}

	int     i;
	t_hero* hero;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		hero = creatures[i].get_hero();
		if (hero == NULL)
			continue;
		has_hero = true;
		if (hero->is_dead())
			continue;
		all_dead = false;
		if (hero->get_spell_points() >= hero->get_maximum_spell_points() * 2)
			continue;
		can_gain = true;

		t_counted_ptr<t_creature_stack> stack = hero;

		hero_array.swap(stack, i);
	}

	std::string text;

	if (!has_hero)
	{
		text = get_text("no_heroes");
		ok_dialog(text, get_dialog_bottom(point));
		play_music(music);
		return;
	}
	if (all_dead == true)
	{
		text = get_text("heroes_dead");
		if (text == "")
			text = k_text_dead_heroes_ineligible;
		ok_dialog(text, get_dialog_bottom(point));
		play_music(music);
		return;
	}
	if (!can_gain)
	{
		text = get_text("empty");
		ok_dialog(text, get_dialog_bottom(point));
		play_music(music);
		return;
	}

	t_counted_ptr<t_dialog_mana_vortex> dialog;

	dialog = new t_dialog_mana_vortex(frame, frame);
	dialog->init_dialog(&hero_array, NULL, get_text("Name"), get_text("Initial"), get_text("Accepted"));
	if (dialog->run_modal())
	{
		m_days_left = k_days_until_full;
		frame->update_army(army);
	}
	play_music(music);
}

VA(0x00446690, 0xc)
void t_adv_mana_vortex::process_new_day()
{
	if (m_days_left > 0)
		m_days_left--;
}

int t_adv_mana_vortex::get_version() const
{
	return k_version;
}

VA(0x004466a0, 0x52)
bool t_adv_mana_vortex::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	if (version < 1)
		return true;
	m_days_left = get<unsigned char>(stream);
	return true;
}

bool t_adv_mana_vortex::write(std::streambuf& stream) const
{
	put<unsigned char>(stream, m_days_left);
	return true;
}
