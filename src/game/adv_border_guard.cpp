#include "precompiled.h"

#include "adv_border_guard.h"

#include <list>

#include "adv_object_strings.h"
#include "adventure_map.h"
#include "adventure_sounds.h"
#include "army.h"
#include "basic_dialog.h"
#include "creature_array.h"
#include "footprint.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "replace_keywords.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"
#include "va.h"

namespace
{
	DATA(0x00a8ef3c)
	t_register_with_type<t_adv_border_guard> const k_registration(k_adv_object_border_guard);

	DATA(0x00973bc0)
	float const k_value_with_key = 1500.0f;
}

VA(0x00439530, 0x11b)
t_adv_border_guard::t_adv_border_guard(std::string const& model_name, t_qualified_adv_object_type const& type)
	: t_stationary_adventure_object(model_name)
{
	m_color = type.major_subtype();
}

// Evidence: 2002 has the same calls, but takes the type of the tent from `new` and does not give it back, and does not set the default
// result. The second dialog stands in the outermost scope: only so its music shares no place in the frame.
VA(0x004396e0, 0x683)
void t_adv_border_guard::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                          t_adventure_frame* frame)
{
	t_player* player = army->get_owner();

	if (player == 0)
		return;

	bool has_key = player->has_key(m_color);

	if (player->is_computer())
	{
		if (has_key)
		{
			remove_chains(*this);
			destroy();
		}
		return;
	}
	if (!has_key)
	{
		std::string text;
		std::string tent_name;

		tent_name = ::get_name(t_qualified_adv_object_type(k_adv_object_keymaster_tent, m_color, 0));
		text = replace_keywords(get_text("Denied"), "%keymaster_tent_name", tent_name);
		
		t_basic_dialog* dialog = new t_basic_dialog(0);
		dialog->set_text(text, k_justify_center);
		dialog->add_ok_button();
		dialog->open(get_dialog_bottom(point), true, k_align_bottom, false);

		t_sound_cache music = get_music_playing();

		stop_music();
		get_dialog_sound(k_dialog_sound_quest)->play(get_sound_volume(), false, false);
		dialog->run_modal(false);
		play_music(music);
		return;
	}

	t_basic_dialog* dialog = new t_basic_dialog(0);

	dialog->set_text(get_text("Accepted"), k_justify_center);
	dialog->add_cancel_button();
	dialog->add_ok_button();
	dialog->set_default_result(0);
	dialog->open(get_dialog_bottom(point), true, k_align_bottom, false);

	t_sound_cache music = get_music_playing();

	stop_music();
	get_dialog_sound(k_dialog_sound_quest)->play(get_sound_volume(), false, false);
	if (dialog->run_modal(false))
	{
		remove_chains(*this);
		destroy();
	}
	play_music(music);
}

VA(0x00439d70, 0x34a)
void remove_chains(t_adventure_object& object)
{
	t_adventure_map*                              map = object.get_map();
	t_level_map_point_2d                          position;
	t_map_point_2d                                size;
	t_map_point_2d                                offset;
	t_level_map_point_2d                          neighbor;
	std::list<t_counted_ptr<t_adventure_object> > objects;

	objects.push_back(&object);
	while (!objects.empty())
	{
		position = objects.back()->get_position();
		size = objects.back()->get_footprint().get_size();
		objects.pop_back();
		for (offset.row = -1; offset.row <= size.row; offset.row++)
		{
			for (offset.column = -1; offset.column <= size.column; offset.column++)
			{
				if ((offset.row == -1 || offset.row == size.row) && (offset.column == -1 || offset.column == size.column))
					continue;
				neighbor = position + offset;
				if (!map->is_valid(neighbor))
					continue;

				t_adventure_tile& tile = map->get_adv_tile(neighbor);
				int               i = tile.get_intersecting_object_count();

				while (i--)
				{
					int                            id = tile.get_intersecting_object_id(i);
					t_adventure_object&            adv_object = map->get_adv_object(id);
					t_stationary_adventure_object* link = dynamic_cast<t_stationary_adventure_object*>(&adv_object);

					if (link == 0)
						continue;
					if (link->get_type().get() == k_adv_object_chain)
					{
						objects.push_back(link);
						link->destroy();
					}
				}
			}
		}
	}
}

VA(0x0043a0c0, 0x40)
bool t_adv_border_guard::write(std::streambuf& stream) const
{
	put<int>(stream, 0); // nothing reads it
	return true;
}

VA(0x0043a100, 0x38)
bool t_adv_border_guard::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	int unused = get<int>(stream); // Dead in retail (never read): the 0 of write

	return true;
}

VA(0x0043a140, 0x34)
float t_adv_border_guard::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	if (army.get_owner()->has_key(m_color))
		return k_value_with_key;
	return 0;
}
