#include "precompiled.h"

#include "gateway.h"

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
#include "va.h"

namespace
{
	DATA(0x00abad0c)
	t_object_registration<t_gateway> g_gateway_registration(k_adv_object_gateway);
}

VA(0x00722050, 0x15e)
t_gateway::t_gateway(std::string const& model_name)
	: t_gateway_base(model_name)
{
}

// Evidence: every call agrees with the debug build, but the budget at the last destructors is 20
// tuples too large, as in t_adv_ferry.
VA(0x00722270, 0x9e6)
void t_gateway::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                 t_adventure_frame* frame)
{
	std::vector<t_counted_ptr<t_gateway> > exits = m_map->get_gateways(get_gateway_type());

	if (army->get_owner()->is_computer())
	{
		t_adventure_path const& path = m_map->get_ai().get_current_path();
		t_adv_map_point         position = point + get_direction_offset(direction);
		t_gateway_base const*   exit = ai_select_gateway_exit(path, exits, this, army, position);

		if (exit)
			teleport_army(*exit, army, frame, true);
		return;
	}

	int                                    selected = -1;
	std::vector<t_counted_ptr<t_gateway> > choices;
	t_level_map_point_2d_list              points;
	std::vector<std::string>               names;
	unsigned int                           i = 0;

	for (i = 0; i < exits.size(); i++)
	{
		if (this != exits[i].get())
		{
			points.push_back(exits[i]->get_position());
			names.push_back(exits[i]->get_identifier());
			choices.push_back(exits[i]);
		}
	}

	t_sound_cache music = get_music_playing();

	stop_music();
	get_dialog_sound(k_dialog_sound_portal)->play(get_sound_volume());
	if (choices.empty())
	{
		ok_dialog(get_text("denied"), true, get_text("name"));
		play_music(music);
		return;
	}

	t_counted_ptr<t_dialog_teleporter_entrance> dialog;

	dialog = new t_dialog_teleporter_entrance(frame);
	dialog->init_dialog(points, names, 0, get_text("Name"), get_text("Initial"));
	dialog->run_modal();
	play_music(music);

	selected = dialog->get_selected_exit();
	if (selected == -1)
		return;
	teleport_army(*choices[selected], army, frame, true);
}

VA(0x00722c60, 0x75)
void t_gateway::destroy()
{
	m_map->remove_gateway(this);
	t_gateway_base::destroy();
}

VA(0x00722ce0, 0x81)
void t_gateway::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_gateway_base::place(map, point);
	map.add_gateway(this);
}

VA(0x00722d70, 0x106)
void t_gateway::pathing_destination_query(t_adventure_path_point const& point, t_adventure_path_finder& finder) const
{
	std::vector<t_counted_ptr<t_gateway> > exits = m_map->get_gateways(get_gateway_type());
	int                                    i;

	for (i = 0; i < exits.size(); i++)
	{
		if (this != exits[i].get())
		{
			t_adv_map_point space;

			if (exits[i]->find_adjacent_space(space, *finder.get_army()))
			{
				space.on_bridge = false;
				finder.push(space, point, 0, 0, 0, k_army_path_keep_state);
			}
		}
	}
}
