#include "precompiled.h"

#include "campfire.h"

#include "adventure_frame.h"
#include "adventure_sounds.h"
#include "army.h"
#include "basic_dialog.h"
#include "keyword_replacer.h"
#include "material_array.h"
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
	DATA(0x00aa5b20)
	t_object_registration<t_campfire> const k_registration(k_adv_object_campfire);
}

VA(0x005aeb50, 0x1b6)
t_campfire::t_campfire(t_stationary_adventure_object const& object)
	: t_stationary_adventure_object(object)
{
	m_gold = random(3, 5) * 100;
	m_material.material = random(1, k_gems);
	m_material.amount = m_gold / 100;
	if (m_material.material <= k_ore)
		m_material.amount *= 2;
}

VA(0x005aeda0, 0x37d)
void t_campfire::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                  t_adventure_frame* frame)
{
	t_player* player = army->get_owner();

	player->gain(k_gold, m_gold);
	player->gain(m_material.material, m_material.amount);
	if (!army->get_owner()->is_computer())
	{
		t_screen_point   position; // Dead in retail (never used)
		std::string      text;
		t_material_array materials;
		t_basic_dialog*  dialog = new t_basic_dialog(0);

		text = get_text("initial");
		materials[k_gold] = m_gold;
		materials[m_material.material] = m_material.amount;
		text = replace_keywords(text, materials);
		dialog->set_text(text, k_justify_center);
		dialog->add_materials(materials, true);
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

VA(0x005af120, 0x4c)
bool t_campfire::write(std::streambuf& stream) const
{
	put<int>(stream, m_gold);
	::write(stream, &m_material, sizeof(m_material));
	return true;
}

VA(0x005af170, 0x54)
bool t_campfire::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	m_gold = get<int>(stream);
	::read(stream, &m_material, sizeof(m_material));
	return true;
}

VA(0x005af1d0, 0x31)
float t_campfire::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	t_player*                player = army.get_owner();
	t_material_values const& values = player->get_material_values();

	return values[k_gold] * m_gold + values[m_material.material] * m_material.amount;
}
