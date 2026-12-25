#include "precompiled.h"

#include "adv_border_gate.h"

#include "adv_object_strings.h"
#include "adventure_sounds.h"
#include "army.h"
#include "basic_dialog.h"
#include "creature_array.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "replace_keywords.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"
#include "town.h"
#include "va.h"

namespace
{
	DATA(0x00a8ef30)
	t_object_registration<t_adv_border_gate> const k_registration(k_adv_object_border_gate);
}

VA(0x00438de0, 0x111)
t_adv_border_gate::t_adv_border_gate(std::string const& model_name)
	: t_stationary_adventure_object(model_name)
{
}

VA(0x00438f90, 0x42a)
void t_adv_border_gate::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                         t_adventure_frame* frame)
{
	t_player* player = army->get_owner();
	int       color = get_major_subtype();

	if (!player->has_key(color))
	{
		if (player != 0 && !player->is_computer())
		{
			std::string                   text;
			std::string                   tent_name;
			t_counted_ptr<t_basic_dialog> dialog;

			t_qualified_adv_object_type tent_type(k_adv_object_keymaster_tent, color);

			tent_name = ::get_name(tent_type);
			text = replace_keywords(get_text("Denied"), "%keymaster_tent_name", tent_name);
			dialog = new t_basic_dialog(0);
			dialog->set_text(text, k_justify_left);
			dialog->add_ok_button();
			dialog->open(get_dialog_bottom(point));

			t_sound_cache music = get_music_playing();

			stop_music();
			get_dialog_sound(k_dialog_sound_quest)->play(get_sound_volume());
			dialog->run_modal();
			play_music(music);
		}
	}
}

VA(0x004393c0, 0x3d)
bool t_adv_border_gate::blocks_army(t_creature_array const& army, t_path_search_type search_type) const
{
	t_player* player = army.get_owner();

	if (player == 0)
		return true;
	return !player->has_key(get_major_subtype());
}

VA(0x00439400, 0x3d)
bool t_adv_border_gate::is_triggered_by(t_creature_array const& army) const
{
	t_player* player = army.get_owner();

	if (player == 0)
		return true;
	return !player->has_key(get_major_subtype());
}

bool t_adv_border_gate::write(std::streambuf& stream) const
{
	put<int>(stream, 0); // nothing reads it back
	return true;
}

bool t_adv_border_gate::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	int gate_version = get<int>(stream); // Dead in retail (never read)

	return true;
}
