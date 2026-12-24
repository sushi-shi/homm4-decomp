#include "precompiled.h"

#include "adv_medicine_wagon.h"

#include "adventure_map.h"
#include "adventure_sounds.h"
#include "ai_value.h"
#include "army.h"
#include "artifact.h"
#include "artifact_properties.h"
#include "basic_dialog.h"
#include "bitmap_layer_cache_window.h"
#include "creature_array.h"
#include "default_artifacts.h"
#include "external_string.h"
#include "hero_keyword_replacer.h"
#include "minimum_maximum.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "random.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"
#include "va.h"

namespace
{
	float const k_minimum_ai_value = 250;

	DATA(0x00a8f09c)
	t_object_registration<t_adv_medicine_wagon> k_registration(k_adv_object_medicine_wagon);
}

VA(0x00446970, 0x11f)
t_adv_medicine_wagon::t_adv_medicine_wagon(std::string const& model_name)
	: t_stationary_adventure_object(model_name)
{
}

extern t_external_string const k_text_and;

VA(0x00446b30, 0x9a6)
void t_adv_medicine_wagon::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                            t_adventure_frame* frame)
{
	t_player* player = army->get_owner();

	if (player == 0)
		return;

	bool                    is_human = !player->is_computer();
	std::vector<t_artifact> artifacts;
	int                     i;

	for (i = 0; i < m_potions.size(); i++)
	{
		if (is_human)
		{
			artifacts.push_back(get_default_artifact(m_potions[i]));
			army->add(artifacts[i]);
		}
		else
			ai_give_artifact_to_army(*static_cast<t_creature_array*>(army), get_default_artifact(m_potions[i]));
	}
	destroy();
	if (!player->is_computer())
	{
		std::string                                text;
		std::string                                list;
		t_counted_ptr<t_bitmap_layer_cache_window> window;
		t_cached_ptr<t_bitmap_layer>               icon;
		t_basic_dialog*                            dialog = new t_basic_dialog(0);

		text = get_text("Initial");
		for (i = 0; i < artifacts.size(); i++)
		{
			list += artifacts[i].get_name(false);
			if (i + 2 < artifacts.size())
				list += ", ";
			else if (i + 1 < artifacts.size())
				list += " " + k_text_and.get() + " ";
		}
		dialog->set_text(replace_keywords(text, "%artifact_list", list), k_justify_center);
		for (i = 0; i < artifacts.size(); i++)
		{
			icon = get_icon(m_potions[i]);
			window = new t_bitmap_layer_cache_window(icon, t_screen_point(0, 0), dialog, false);
			window->set_help_balloon_text(artifacts[i].get_name(false));
			window->set_right_click_text(artifacts[i].get_help_text());
			dialog->add_display_window(window, artifacts[i].get_name(false));
		}
		dialog->add_ok_button();
		dialog->set_title(get_name());
		dialog->open(get_dialog_bottom(point), true, k_align_bottom, false);

		t_sound_cache music = get_music_playing();

		stop_music();
		get_dialog_sound(k_dialog_sound_treasure)->play(get_sound_volume(), false, false);
		dialog->run_modal(false);
		play_music(music);
	}
}

VA(0x004474e0, 0x1da)
void t_adv_medicine_wagon::initialize(t_adventure_map& map)
{
	int count = random(2, 3);
	int i;

	for (i = 0; i < count; i++)
		m_potions.push_back(map.get_random_potion());
}

VA(0x004476c0, 0x9d)
bool t_adv_medicine_wagon::write(std::streambuf& stream) const
{
	int i;

	put<unsigned char>(stream, m_potions.size());
	for (i = 0; i < m_potions.size(); i++)
		put<t_artifact_type>(stream, m_potions[i]);
	return true;
}

VA(0x00447760, 0x1ff)
bool t_adv_medicine_wagon::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	int count = get<unsigned char>(stream);
	int i;

	for (i = 0; i < count; i++)
		m_potions.push_back(static_cast<t_artifact_type>(get<int>(stream)));
	return true;
}

VA(0x00447960, 0x3d)
float t_adv_medicine_wagon::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int distance) const
{
	return maximum(army.get_owner()->ai_get_artifact_value(k_artifact_item) * 2, k_minimum_ai_value);
}
