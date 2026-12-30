#include "precompiled.h"

#include "adv_prison.h"

#include "adventure_ai.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_sounds.h"
#include "army.h"
#include "basic_dialog.h"
#include "creature_detail_display.h"
#include "external_string.h"
#include "format_string.h"
#include "hero.h"
#include "material.h"
#include "mouse_event.h"
#include "music.h"
#include "object_registration.h"
#include "owned_ptr.h"
#include "player.h"
#include "popup_window.h"
#include "replace_keywords.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"

namespace
{
	int const k_map_version = 1;
	int const k_version = 1;

	t_object_registration<t_adv_prison> k_registration(k_adv_object_prison);
}

VA(0x00467900, 0x14e)
t_adv_prison::t_adv_prison(std::string const& model_name)
	: t_stationary_adventure_object(model_name), m_hero(new t_hero), m_is_hero_missing(false)
{
}

VA(0x00467b00, 0x3be)
void t_adv_prison::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                    t_adventure_frame* frame)
{
	t_counted_ptr<t_adventure_map> map = frame->get_map();
	t_player*                      player = army->get_owner();

	if (player == NULL)
		return;
	if (!player->is_computer())
	{
		t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(NULL);
		std::string                   text;

		text = replace_keywords(get_text("Initial"), m_hero);
		dialog->set_text(text);
		dialog->add_ok_button();
		dialog->add_creature(*m_hero, false);
		frame->update();
		dialog->open();

		t_sound_cache music = get_music_playing();

		stop_music();
		get_dialog_sound(k_dialog_sound_thieves_guild)->play(get_sound_volume());
		dialog->run_modal();
		play_music(music);
	}

	if (army->get_creatures().can_add_hero())
		army->get_creatures().add(m_hero, t_creature_array::k_any_slot);
	else
	{
		t_army*           new_army = new t_army;
		t_creature_array& creatures = new_army->get_creatures();

		creatures.add(m_hero, t_creature_array::k_any_slot);
		new_army->set_owner(army->get_owner_number());
		t_army* placed_army = frame->create_army(this, new_army, new_army);

		placed_army->trigger_events();
	}
	destroy();
}

VA(0x00467ed0, 0x6)
int t_adv_prison::get_version() const
{
	return k_version;
}

VA(0x00467ee0, 0x36)
bool t_adv_prison::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	if (version < 0 || version > k_version)
		return false;
	if (version == 0)
	{
		m_is_hero_missing = true;
		return true;
	}
	m_is_hero_missing = false;
	return m_hero->read(stream);
}

VA(0x00467f20, 0x72)
bool t_adv_prison::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	m_is_hero_missing = false;

	unsigned short version = get<unsigned short>(stream);

	if (version > k_map_version)
		return false;
	if (version == 0)
		return true;
	return m_hero->read_from_map(stream);
}

VA(0x00467fa0, 0x13)
bool t_adv_prison::write(std::streambuf& stream) const
{
	return m_hero->write(stream);
}

VA(0x00467fc0, 0x3f)
bool t_adv_prison::preplacement(t_adventure_map& map, int pass)
{
	bool object_waits = t_stationary_adventure_object::preplacement(map, pass);
	bool hero_waits = m_hero->preplacement(map, pass, NULL);

	return object_waits || hero_waits;
}

VA(0x00468000, 0x1d)
void t_adv_prison::process_new_day()
{
	t_stationary_adventure_object::process_new_day();
	m_hero->process_new_day(NULL, false, NULL, 0);
}

VA(0x00468020, 0x2b)
void t_adv_prison::read_postplacement(t_adventure_map& map)
{
	t_stationary_adventure_object::read_postplacement(map);
	if (m_is_hero_missing)
		m_hero->derandomize(map, NULL);
	m_hero->read_postplacement(map);
}

VA(0x00468050, 0xed)
float t_adv_prison::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	t_player* player = army.get_owner();
	float     value = 0.0f;

	if (army.can_add_hero())
	{
		t_owned_ptr<t_creature_array> new_army = ai_copy_of_creature_array(army);

		new_army->add(m_hero, t_creature_array::k_any_slot);
		value = new_army->ai_value() - army.ai_value();
	}
	else
		value = m_hero->ai_value();
	return value + player->get_material_value(k_gold) * 1500.0f;
}

VA(0x00468140, 0x513)
void t_adv_prison::right_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	t_skill_mastery level = get_information_level();

	if (level < k_mastery_basic)
	{
		t_stationary_adventure_object::right_click(event, frame);
		return;
	}

	t_window*                     main_window = t_window::get_main_window();
	t_screen_point                point = event.screen_point;
	t_counted_ptr<t_basic_dialog> dialog;
	std::string                   text = get_text("scouting");

	point = main_window->to_client(point);

	t_popup_window* popup = new t_popup_window(point, main_window);

	popup->set_cursor(frame->get_cursor(false));
	dialog = new t_basic_dialog(popup);
	dialog->add_creature(*m_hero, true);

	std::string level_text = k_text_hero_level;

	level_text = replace_keywords(level_text, "%level", format_string("%i", m_hero->get_level()));
	level_text = replace_keywords(level_text, "%class_name", m_hero->get_class_name());
	text = replace_keywords(text, "%hero_class", level_text);
	text = replace_keywords(text, m_hero.get());
	dialog->set_text(text);
	dialog->open(t_screen_point(0, 0), main_window->get_client_rect() - point, true, k_align_top, false);
	popup->fit_to_parent_rect();
}
