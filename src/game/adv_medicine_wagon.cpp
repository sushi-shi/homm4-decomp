#include "precompiled.h"

#include "adv_medicine_wagon.h"

#include "adv_object_model.h"
#include "adventure_ai.h"
#include "adventure_frame.h"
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
#include "minimum_maximum.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "random.h"
#include "replace_keywords.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"

namespace
{
	float const k_minimum_ai_value = 250;

	DATA_AT(0x00a8f09c)
	t_object_registration<t_adv_medicine_wagon> const k_registration(k_adv_object_medicine_wagon);
}

VA(0x00446970, 0x11f)
t_adv_medicine_wagon::t_adv_medicine_wagon(std::string const& model_name)
	: t_stationary_adventure_object(model_name)
{
}

// The army takes all potions of the wagon, and the wagon is gone. A player gets them into the
// army and sees a dialog with their pictures and their names, the last two joined by the text
// for "and"; the computer has each one handed out among its army and sees nothing. An army
// without an owner leaves the wagon as it is.
VA(0x00446b30, 0x9a6)
void t_adv_medicine_wagon::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                            t_adventure_frame* frame)
{
	t_player* player = army->get_owner();

	if (player == NULL)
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
			ai_give_artifact_to_army(army->get_creatures(), get_default_artifact(m_potions[i]));
	}
	destroy();
	if (!player->is_computer())
	{
		std::string                                text;
		std::string                                list;
		t_counted_ptr<t_bitmap_layer_cache_window> window;
		t_cached_ptr<t_bitmap_layer>               icon;
		t_basic_dialog*                            dialog = new t_basic_dialog(NULL);

		text = get_text("Initial");
		for (i = 0; i < artifacts.size(); i++)
		{
			list += artifacts[i].get_name(false);
			if (i + 2 < artifacts.size())
				list += ", ";
			else if (i + 1 < artifacts.size())
				list += " " + k_text_and.get() + " ";
		}
		dialog->set_text(replace_keywords(text, "%artifact_list", list));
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
		dialog->open(get_dialog_bottom(point));

		t_sound_cache music = get_music_playing();

		stop_music();
		get_dialog_sound(k_dialog_sound_treasure)->play(get_sound_volume());
		dialog->run_modal();
		play_music(music);
	}
}

// The help text speaks of "a potion or two"; there are two or three.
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
		m_potions.push_back(get<t_artifact_type>(stream));
	return true;
}

VA(0x00447960, 0x3d)
float t_adv_medicine_wagon::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	return std::_cpp_max(army.get_owner()->ai_get_artifact_value(k_artifact_item) * 2, k_minimum_ai_value);
}
