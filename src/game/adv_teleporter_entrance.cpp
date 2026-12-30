#include "precompiled.h"

#include "adv_teleporter_entrance.h"

#include "adv_teleporter_exit.h"
#include "adventure_ai.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_path.h"
#include "adventure_path_finder.h"
#include "adventure_sounds.h"
#include "army.h"
#include "creature_array.h"
#include "dialog_teleporter_entrance.h"
#include "direction.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "simple_dialog.h"
#include "sound.h"
#include "sound_configurations.h"

namespace
{
	DATA_AT(0x00a97f24)
	t_object_registration<t_adv_teleporter_entrance> const k_registration(k_adv_object_teleporter_entrance);
}

VA(0x00471060, 0x15e)
t_adv_teleporter_entrance::t_adv_teleporter_entrance(std::string const& model_name)
	: t_gateway_base(model_name)
{
}

VA(0x00471280, 0x8f1)
void t_adv_teleporter_entrance::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                                 t_adventure_frame* frame)
{
	std::vector<t_counted_ptr<t_adv_teleporter_exit> > exits = m_map->get_teleporter_exits(get_teleporter_type());

	if (army->get_owner()->is_computer())
	{
		t_adventure_path const& path = m_map->get_ai().get_current_path();
		t_adv_map_point         position = point + get_direction_offset(direction);
		t_gateway_base const*   exit = ai_select_gateway_exit(path, exits, this, army, position);

		if (exit)
			teleport_army(*exit, army, frame, true);
		return;
	}

	t_level_map_point_2d_list points;
	std::vector<std::string>  names;
	unsigned int              i;
	int                       selected = 0;

	if (exits.empty())
	{
		ok_dialog(get_text("denied"), true, get_text("name"));
		return;
	}
	for (i = 0; i < exits.size(); i++)
	{
		points.push_back(exits[i]->get_position());
		names.push_back(exits[i]->get_identifier());
	}

	t_counted_ptr<t_dialog_teleporter_entrance> dialog;

	dialog = new t_dialog_teleporter_entrance(frame);
	dialog->init_dialog(points, names, selected, get_text("Name"), get_text("Initial"));

	t_sound_cache music = get_music_playing();

	stop_music();
	get_dialog_sound(k_dialog_sound_portal)->play(get_sound_volume());
	dialog->run_modal();
	play_music(music);

	selected = dialog->get_selected_exit();
	if (selected == t_dialog_teleporter_entrance::k_no_exit)
		return;
	teleport_army(*exits[selected], army, frame, false);
}

VA(0x00471b80, 0x101)
void t_adv_teleporter_entrance::pathing_destination_query(t_adventure_path_point const& point, t_adventure_path_finder& finder) const
{
	std::vector<t_counted_ptr<t_adv_teleporter_exit> > exits = m_map->get_teleporter_exits(get_teleporter_type());
	int                                                i;

	for (i = 0; i < exits.size(); i++)
	{
		t_adv_map_point space;

		if (exits[i]->find_adjacent_space(space, *finder.get_army()))
		{
			space.on_bridge = false;
			finder.push(space, point, 0, 0, 0, k_army_path_keep_state);
		}
	}
}
