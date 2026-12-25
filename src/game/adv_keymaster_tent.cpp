#include "precompiled.h"

#include "adv_keymaster_tent.h"

#include "adv_object_strings.h"
#include "adventure_frame.h"
#include "adventure_sounds.h"
#include "army.h"
#include "basic_dialog.h"
#include "creature_array.h"
#include "external_string.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "simple_dialog.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"
#include "va.h"

namespace
{
	DATA(0x00a8f030)
	t_register_with_type<t_adv_keymaster_tent> const k_registration(k_adv_object_keymaster_tent);
}

VA(0x00443110, 0x161)
t_adv_keymaster_tent::t_adv_keymaster_tent(std::string const& model_name, t_qualified_adv_object_type const& type)
	: t_single_use_object(model_name)
{
	m_guard_color = type.major_subtype();
}

VA(0x00443310, 0x411)
void t_adv_keymaster_tent::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                            t_adventure_frame* frame)
{
	t_creature_array& creatures = army->get_creatures(); // Dead in retail (never read)
	t_player*         player = army->get_owner();
	std::string       text;

	if (player == 0)
		return;

	t_sound_cache music = get_music_playing();

	if (!player->is_computer())
	{
		stop_music();
		get_dialog_sound(k_dialog_sound_quest)->play(get_sound_volume(), false, false);
	}
	if (player->has_key(get_guard_color()))
	{
		if (player->is_computer())
			return;
		text = get_text("Empty");
		ok_dialog(text, get_dialog_bottom(point), "", false);
		play_music(music);
		return;
	}
	player->set_key(get_guard_color(), true);
	if (player->is_computer())
		return;

	t_basic_dialog* dialog = new t_basic_dialog(0);

	dialog->set_text(get_text("Initial"), k_justify_center);
	dialog->add_ok_button();
	dialog->open(get_dialog_bottom(point), true, k_align_bottom, false);
	dialog->run_modal(false);
	play_music(music);
}

VA(0x00443730, 0x220)
std::string t_adv_keymaster_tent::get_balloon_help() const
{
	std::string        text = t_stationary_adventure_object::get_name();
	t_adventure_frame* frame = get_adventure_frame();
	t_army const*      army = frame->get_selected_army();

	if (army == 0)
		return text;

	t_player* player = army->get_owner();

	if (player == 0)
		return text;
	if (player->has_key(get_guard_color()))
	{
		text += " ";
		text += k_text_visited;
	}
	return text;
}

void t_adv_keymaster_tent::visit(t_hero* hero)
{
}

VA(0x00443950, 0x34)
float t_adv_keymaster_tent::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	if (army.get_owner()->has_key(get_guard_color()))
		return 0;
	return 3000;
}
