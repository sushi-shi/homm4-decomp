#include "precompiled.h"

// FLAGGED FOR CLEANUP (accepted for 100%): nothing here needs this line. With it the adjustors and
// the type information stand in the order of the original.
class t_window;

#include "adv_ferry.h"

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
	DATA_AT(0x00a8f00c)
	t_object_registration<t_adv_ferry> g_adv_ferry_registration(k_adv_object_ferry);
}

VA(0x0043fe90, 0x15e)
t_adv_ferry::t_adv_ferry(std::string const& model_name)
	: t_gateway_base(model_name)
{
}

VA(0x00440170, 0x9df)
void t_adv_ferry::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                   t_adventure_frame* frame)
{
	std::vector<t_counted_const_ptr<t_adv_ferry> > ferries = m_map->get_ferries_in_group(this);
	std::vector<t_counted_const_ptr<t_adv_ferry> > exits;
	t_level_map_point_2d_list                      points;
	std::vector<std::string>                       names;
	unsigned int                                   i;

	for (i = 0; i < ferries.size(); i++)
	{
		if (ferries[i].get() != this)
		{
			points.push_back(ferries[i]->get_position());
			names.push_back(ferries[i]->get_name());
			exits.push_back(ferries[i]);
		}
	}
	if (army->get_owner()->is_computer())
	{
		t_adventure_path const& path = m_map->get_ai().get_current_path();
		t_adv_map_point         position = point + get_direction_offset(direction);
		t_gateway_base const*   exit = ai_select_gateway_exit(path, ferries, this, army, position);

		if (exit)
			teleport_army(*exit, army, frame, true);
		return;
	}

	t_sound_cache music = get_music_playing();

	stop_music();
	get_dialog_sound(k_dialog_sound_shipyard)->play(get_sound_volume());
	if (exits.empty())
	{
		ok_dialog(get_text("denied"), true, get_text("Name"));
		play_music(music);
		return;
	}

	t_counted_ptr<t_dialog_teleporter_entrance> dialog;

	dialog = new t_dialog_teleporter_entrance(frame);
	dialog->init_dialog(points, names, 0, get_text("Name"), get_text("Initial"));
	dialog->run_modal();
	play_music(music);

	int selected = dialog->get_selected_exit();

	if (selected == -1)
		return;
	teleport_army(*exits[selected], army, frame, true);
}

VA(0x00440c80, 0x81)
void t_adv_ferry::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_gateway_base::place(map, point);
	map.add_ferry(this);
}

VA(0x00440d10, 0x75)
void t_adv_ferry::destroy()
{
	t_gateway_base::destroy();
	m_map->remove_ferry(this);
}

VA(0x00440d90, 0x102)
void t_adv_ferry::pathing_destination_query(t_adventure_path_point const& point, t_adventure_path_finder& finder) const
{
	std::vector<t_counted_const_ptr<t_adv_ferry> >           ferries = m_map->get_ferries_in_group(this);
	std::vector<t_counted_const_ptr<t_adv_ferry> >::iterator ferry;

	for (ferry = ferries.begin(); ferry != ferries.end(); ferry++)
	{
		if (this != ferry->get())
		{
			t_adv_map_point space;

			if ((*ferry)->find_adjacent_space(space, *finder.get_army()))
			{
				space.on_bridge = false;
				finder.push(space, point, 0, 0, 0, k_army_path_keep_state);
			}
		}
	}
}
