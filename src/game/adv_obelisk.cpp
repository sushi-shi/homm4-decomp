#include "precompiled.h"

#include "adv_obelisk.h"

#include <list>

#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_sounds.h"
#include "army.h"
#include "basic_dialog.h"
#include "creature_array.h"
#include "enum_operators.h"
#include "footprint.h"
#include "music.h"
#include "obelisk_marker.h"
#include "object_registration.h"
#include "player.h"
#include "puzzle_window.h"
#include "random.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"
#include "va.h"

namespace
{
	int const k_version = 1;
	int const k_default_radius = 4;
	int const k_decorative_crack = 6; // the place of "crack" in decorative_subtypes of adv_object_type.cpp

	DATA(0x00a8f0cc)
	t_object_registration<t_adv_obelisk> k_registration(k_adv_object_obelisk);
}

VA(0x00449290, 0x11f)
t_adv_obelisk::t_adv_obelisk(std::string const& model_name)
	: t_stationary_adventure_object(model_name)
{
}

int t_adv_obelisk::get_version() const
{
	return k_version;
}

void t_adv_obelisk::initialize(t_adventure_map& map)
{
}

VA(0x00449450, 0xe3)
bool t_adv_obelisk::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	if (version < 1)
		return true;

	int count = get<int>(stream);

	m_visited.resize(count);
	::read(stream, m_visited.begin(), m_visited.size());
	return true;
}

VA(0x00449540, 0x78)
bool t_adv_obelisk::write(std::streambuf& stream) const
{
	t_stationary_adventure_object::write(stream);
	put<int>(stream, m_visited.size());
	::write(stream, m_visited.begin(), m_visited.size());
	return true;
}

VA(0x004495c0, 0x69c)
void t_adv_obelisk::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                     t_adventure_frame* frame)
{
	int              count = 0;
	int              required = 0; // Dead in retail (never read)
	t_adventure_map* map = frame->get_map();
	t_obelisk_color  color = static_cast<t_obelisk_color>(get_major_subtype());
	t_player*        player = army->get_owner();

	required = map->get_required_obelisks(color);

	t_counted_ptr<t_basic_dialog> dialog;

	dialog = new t_basic_dialog(0);
	if (!player->is_computer() && map->get_obelisk_completed(color))
	{
		dialog->set_text(get_text("completed"));
		dialog->add_ok_button();
		dialog->open(get_dialog_bottom(point), true, k_align_center);
		dialog->run_modal();
		return;
	}

	int number = army->get_owner_number();

	if (number >= 0)
	{
		if (m_visited[number] != true)
		{
			m_visited[number] = true;
			player->inc_obelisk_count(color);

			count = player->get_obelisk_count(color);
			if (count >= map->get_required_obelisks(color) && !map->get_obelisk_treasure_placed(color))
			{
				place_artifact(map, army);
				map->set_obelisk_treasure_placed(color, true);
			}
			if (player->is_computer())
				return;
			dialog->set_text(get_text("initial"));
			dialog->add_ok_button();
			dialog->open(get_dialog_bottom(point), true, k_align_center);
			dialog->run_modal();
		}
		else
		{
			if (player->is_computer())
				return;
			dialog->set_text(get_text("empty"));
			dialog->add_ok_button();
			dialog->open(get_dialog_bottom(point), true, k_align_center);
			dialog->run_modal();

			return;
		}
	}
	else
		return;

	t_puzzle_window* window = new t_puzzle_window(0, frame, player, color);
	t_sound_cache    music = get_music_playing();

	stop_music();
	get_dialog_sound(k_dialog_sound_puzzle)->play(get_sound_volume());
	window->run_modal();
	play_music(music);
}

VA(0x00449c60, 0x7ab)
void t_adv_obelisk::place_artifact(t_adventure_map* map, t_army* army)
{
	t_level_map_point_2d                        center;
	t_level_map_point_2d                        point;
	t_map_point_2d                              size;
	t_map_point_2d                              offset;
	t_obelisk_color                             color = static_cast<t_obelisk_color>(get_major_subtype());
	std::vector<t_level_map_point_2d>           search_locations;
	std::vector<t_level_map_point_2d>           candidates;
	std::vector<t_stationary_adventure_object*> decorations;
	std::vector<t_level_map_point_2d>           object_positions;
	std::vector<int>                            radii;
	std::list<t_obelisk_marker>                 markers = map->get_obelisk_marker_list(color);
	int                                         i;
	int                                         extent;
	t_direction                                 direction;
	int                                         radius;

	if (markers.size() != 0)
	{
		std::list<t_obelisk_marker>::iterator marker = markers.begin();

		while (marker != markers.end())
		{
			center = marker->get_location();
			search_locations.push_back(center);
			radius = marker->get_radius();
			radii.push_back(radius);
			marker++;
		}
		size = t_map_point_2d(1, 1);
	}
	else
	{
		size = get_footprint().get_size();
		center = map->get_object_pos(m_map_id);
		search_locations.push_back(center);
		radii.push_back(k_default_radius);
	}
	for (i = 0; i < search_locations.size(); i++)
	{
		// Retail bug: this is half the radius. So the treasure never lies as far from a marker as
		// the map maker allowed, and the test of the distance below refuses no cell near a marker.
		extent = (radii[i] + 0.5) * 0.5;

		for (offset.row = -extent; offset.row < size.row + extent; offset.row++)
		{
			for (offset.column = -extent; offset.column < size.column + extent; offset.column++)
			{
				// Retail bug: the direction is not used, so every cell that fits is
				// entered eight times.
				for (direction = k_direction_northeast; direction < k_direction_count; enum_incr(direction))
				{
					point = search_locations[i] + offset;
					if (!map->is_valid(point))
						continue;
					if (!map->is_land(point))
						continue;

					t_map_point_2d difference = point - search_locations[i];

					if (distance(difference) > radii[i])
						continue;

					t_adventure_tile& tile = map->get_adv_tile(t_level_map_point_2d(point, search_locations[i].level));
					t_terrain_type    terrain = tile.get_terrain();

					if (terrain == k_terrain_volcanic || terrain == k_terrain_lava)
						continue;
					if (tile.blocks_army(army->get_creatures(), *map, false, k_path_search_visible))
						continue;

					bool found = false;
					int  k = tile.get_intersecting_object_count();

					while (k-- > 0)
					{
						int                            id = tile.get_intersecting_object_id(k);
						t_stationary_adventure_object* object
							= dynamic_cast<t_stationary_adventure_object*>(&map->get_adv_object(id));

						if (object != 0)
						{
							t_qualified_adv_object_type type = object->get_type();
							int                         subtype = object->get_major_subtype();

							if (type.get() == k_adv_object_decorative && subtype == k_decorative_crack)
							{
								t_level_map_point_2d position = map->get_object_pos(id);

								decorations.push_back(object);
								object_positions.push_back(position);
								found = true;
								break;
							}
						}
					}
					if (!found)
						candidates.push_back(point);
				}
			}
		}
	}
	if (candidates.size() == 0)
	{
		if (decorations.size() != 0)
		{
			int index = random(decorations.size());

			decorations[index]->destroy();
			candidates.push_back(object_positions[index]);
		}
		else
			candidates.push_back(army->get_position());
	}

	int chosen_index = random(candidates.size());

	map->set_obelisk_artifact_position(color, t_level_map_point_2d(candidates[chosen_index], candidates[chosen_index].level));
}

VA(0x0044a410, 0x20)
void t_adv_obelisk::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_stationary_adventure_object::place(map, point);
	map.add_obelisk(*this);
}

// Retail bug: it divides by the obelisks that the player has seen, and not by those that are still
// missing. So each one is worth less than the one before, and the last, which shows the treasure,
// least of all.
VA(0x0044a430, 0x91)
float t_adv_obelisk::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	if (m_visited[army.get_owner_number()])
		return 0;

	t_player*        player = army.get_owner();
	t_adventure_map* map = army.get_map();
	t_obelisk_color  color = static_cast<t_obelisk_color>(get_major_subtype());
	int              required = map->get_required_obelisks(color); // Dead in retail (never read)

	return player->ai_get_artifact_value(k_artifact_relic) / (player->get_obelisk_count(color) + 1);
}
