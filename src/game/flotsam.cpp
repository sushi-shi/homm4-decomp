#include "precompiled.h"

#include "flotsam.h"

#include "adventure_frame.h"
#include "adventure_sounds.h"
#include "army.h"
#include "basic_dialog.h"
#include "material_array.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "random.h"
#include "replace_keywords.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"
#include "va.h"

namespace
{
	DATA(0x00aba898)
	t_object_registration<t_flotsam> const k_registration(k_adv_object_flotsam);
}

VA(0x0071afe0, 0x16b)
t_flotsam::t_flotsam(t_stationary_adventure_object const& object)
	: t_stationary_adventure_object(object)
{
	m_wood = random(5, 10);
	m_gold = 1000 - m_wood * 100;
}

VA(0x0071b1e0, 0x37a)
void t_flotsam::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                 t_adventure_frame* frame)
{
	t_player* player = army->get_owner();

	player->gain(k_gold, m_gold);
	player->gain(k_wood, m_wood);
	if (!army->get_owner()->is_computer())
	{
		t_screen_point   position; // Dead in retail (never used)
		std::string      text;
		t_material_array materials;
		t_basic_dialog*  dialog = new t_basic_dialog(0);

		text = get_text("initial");
		materials[k_wood] = m_wood;
		materials[k_gold] = m_gold;
		text = replace_keywords(text, materials);
		dialog->add_materials(materials, true);
		dialog->set_text(text, k_justify_center);
		dialog->add_ok_button();
		frame->update_funds();
		dialog->set_title(get_name());
		dialog->open(get_dialog_bottom(point), true, k_align_bottom, false);

		t_sound_cache music = get_music_playing();

		stop_music();
		get_dialog_sound(k_dialog_sound_treasure)->play(get_sound_volume(), false, false);
		dialog->run_modal(false);
		play_music(music);
	}
	destroy();
}

VA(0x0071b560, 0x79)
bool t_flotsam::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	m_gold = get<int>(stream);
	m_wood = get<int>(stream);
	return true;
}

VA(0x0071b5e0, 0x69)
bool t_flotsam::write(std::streambuf& stream) const
{
	put<int>(stream, m_gold);
	put<int>(stream, m_wood);
	return true;
}

VA(0x0071b650, 0x2e)
float t_flotsam::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	t_player*                player = army.get_owner();
	t_material_values const& values = player->get_material_values();

	return values[k_gold] * m_gold + values[k_wood] * m_wood;
}
