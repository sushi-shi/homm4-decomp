#include "precompiled.h"

#include "adv_sea_chest.h"

#include "adv_object_model.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_sounds.h"
#include "army.h"
#include "artifact.h"
#include "artifact_properties.h"
#include "basic_dialog.h"
#include "bitmap_layer_cache_window.h"
#include "default_artifacts.h"
#include "hero_keyword_replacer.h"
#include "mouse_event.h"
#include "music.h"
#include "material.h"
#include "object_registration.h"
#include "player.h"
#include "random.h"
#include "replace_keywords.h"
#include "simple_dialog.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"
#include "treasure_subtype.h"

namespace
{
	DATA_AT(0x00a97e94)
	t_object_registration<t_adv_sea_chest> const k_registration(k_adv_object_treasure, k_sea_chest_subtype);
}

VA(0x00468be0, 0x118)
t_adv_sea_chest::t_adv_sea_chest(std::string const& model_name)
	: t_stationary_adventure_object(model_name)
{
	m_artifact = k_artifact_none;
}

VA(0x00468d90, 0xa1a)
void t_adv_sea_chest::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                       t_adventure_frame* frame)
{
	t_player* player = army->get_owner();

	if (player == NULL)
		return;

	bool is_human = !army->get_owner()->is_computer();

	if (m_gold == 0)
	{
		t_artifact artifact;

		artifact = get_default_artifact(m_artifact);
		army->add(artifact);
		if (is_human)
		{
			std::string                                text;
			t_counted_ptr<t_bitmap_layer_cache_window> icon_window;
			t_cached_ptr<t_bitmap_layer>               icon = get_icon(m_artifact);
			t_basic_dialog*                            dialog = new t_basic_dialog(NULL);

			text = get_text("Artifact");
			// Retail bug: the name comes without its article, unlike in the other chests: "you
			// find Ring of Speed inside".
			text = replace_keywords(text, "%an_artifact", artifact.get_name(false));
			dialog->set_text(text);
			icon_window = new t_bitmap_layer_cache_window(icon, t_screen_point(0, 0), dialog, false);
			icon_window->set_help_balloon_text(artifact.get_name(false));
			icon_window->set_right_click_text(artifact.get_help_text());
			dialog->add_display_window(icon_window, artifact.get_name(false));
			dialog->add_ok_button();
			dialog->set_title(get_name());
			dialog->open(get_dialog_bottom(point));

			t_sound_cache music = get_music_playing();

			stop_music();
			get_dialog_sound(k_dialog_sound_treasure)->play(get_sound_volume());
			dialog->run_modal();
			play_music(music);
		}
	}
	else
	{
		player->gain(k_gold, m_gold);
		if (is_human)
		{
			std::string                                text;
			// Dead in retail (never used):
			//
			// Evidence: this function clears it at +0x70 of the frame and gives it an exception
			// state of its own (0x1d) between text and dialog; the debug build calls a
			// constructor and a destructor there.
			t_counted_ptr<t_bitmap_layer_cache_window> icon_window;
			t_basic_dialog*                            dialog = new t_basic_dialog(NULL);

			dialog->add_material(k_gold, m_gold, true, false);
			text = get_text("gold");
			text = replace_keywords(text, m_gold, k_gold);
			dialog->set_text(text);
			dialog->add_ok_button();
			dialog->open(get_dialog_bottom(point));

			t_sound_cache music = get_music_playing();

			stop_music();
			get_dialog_sound(k_dialog_sound_treasure)->play(get_sound_volume());
			dialog->run_modal();
			play_music(music);
		}
	}
	destroy();
	frame->update();
}

VA(0x004697b0, 0x9e)
void t_adv_sea_chest::initialize(t_adventure_map& map)
{
	int roll = random(10);

	switch (roll)
	{
		case 0:
		case 1:
		case 2:
			m_gold = 1000;
			break;
		case 3:
		case 4:
		case 5:
			m_gold = 1500;
			break;
		case 6:
		case 7:
		case 8:
			m_gold = 2000;
			break;
		case 9:
			m_artifact = map.get_random_artifact(k_artifact_treasure);
			m_gold = 0;
			break;
		default:
			m_gold = 1000;
			break;
	}
}

bool t_adv_sea_chest::write(std::streambuf& stream) const
{
	put<t_artifact_type>(stream, m_artifact);
	put<int>(stream, m_gold);
	return true;
}

VA(0x00469850, 0x79)
bool t_adv_sea_chest::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	m_artifact = get<t_artifact_type>(stream);
	m_gold = get<int>(stream);
	return true;
}

float t_adv_sea_chest::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	t_player* player = army.get_owner();
	float     gold_value = player->get_material_value(k_gold) * 1500.0f * 0.9f;

	return gold_value + player->ai_get_artifact_value(k_artifact_treasure) * 0.1f;
}

VA(0x004698d0, 0x242)
void t_adv_sea_chest::right_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	t_skill_mastery level = get_information_level();

	if (level < k_mastery_basic)
	{
		t_stationary_adventure_object::right_click(event, frame);
		return;
	}

	std::string             text = get_text("scouting");
	t_hero_keyword_replacer replacer;

	if (m_gold > 0)
		replacer.add_material(m_gold, k_gold);
	if (m_artifact != k_artifact_none)
		replacer.add_artifact(get_default_artifact(m_artifact));
	show_popup_text(replacer(text), event.screen_point);
}
