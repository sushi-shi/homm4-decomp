#include "precompiled.h"

#include "adv_obelisk.h"

#include <list>

#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_sounds.h"
#include "army.h"
#include "basic_dialog.h"
#include "creature_array.h"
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

// Evidence: only adv_obelisk uses the two in the debug build.
inline int const& minimum(int const& left, int const& right)
{
	return left < right ? left : right;
}

inline int t_adventure_map::get_required_obelisks(t_obelisk_color color) const
{
	return minimum(m_obelisk_data[color].get_needed_count(), m_obelisk_counts[color]);
}

namespace
{
	int const k_version = 1;
	int const k_default_radius = 4;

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
	t_adventure_map*              map = frame->get_map();
	t_obelisk_color               color = static_cast<t_obelisk_color>(get_major_subtype());
	t_player*                     player = army->get_owner();
	t_counted_ptr<t_basic_dialog> dialog;

	dialog = new t_basic_dialog(0);
	if (!player->is_computer() && map->get_obelisk_completed(color))
	{
		dialog->set_text(get_text("completed"), k_justify_center);
		dialog->add_ok_button();
		dialog->open(get_dialog_bottom(point), true, k_align_center, false);
		dialog->run_modal(false);
		return;
	}

	int number = army->get_owner_number();

	if (number >= 0)
	{
		if (m_visited[number] != true)
		{
			m_visited[number] = true;
			player->inc_obelisk_count(color);

			int count = player->get_obelisk_count(color);

			if (count >= map->get_required_obelisks(color) && !map->get_obelisk_treasure_placed(color))
			{
				place_artifact(map, army);
				map->set_obelisk_treasure_placed(color, true);
			}
			if (player->is_computer())
				return;
			dialog->set_text(get_text("initial"), k_justify_center);
			dialog->add_ok_button();
			dialog->open(get_dialog_bottom(point), true, k_align_center, false);
			dialog->run_modal(false);
		}
		else
		{
			if (player->is_computer())
				return;
			dialog->set_text(get_text("empty"), k_justify_center);
			dialog->add_ok_button();
			dialog->open(get_dialog_bottom(point), true, k_align_center, false);
			dialog->run_modal(false);

			return;
		}
	}
	else
		return;

	t_puzzle_window* window = new t_puzzle_window(0, frame, player, color);
	t_sound_cache    music = get_music_playing();

	stop_music();
	get_dialog_sound(k_dialog_sound_puzzle)->play(get_sound_volume(), false, false);
	window->run_modal(false);
	play_music(music);
}

VA(0x00449c60, 0x7ab)
void t_adv_obelisk::place_artifact(t_adventure_map* map, t_army* army)
{
	t_level_map_point_2d                                       center;
	t_level_map_point_2d                                       point;
	t_obelisk_color                                            color = static_cast<t_obelisk_color>(get_major_subtype());
	std::vector<t_level_map_point_2d>                          centers;
	std::vector<t_level_map_point_2d>                          candidates;
	std::vector<t_stationary_adventure_object*> decorations;
	std::vector<t_level_map_point_2d>                          decoration_positions;
	std::vector<int>                                           radii;
	std::list<t_obelisk_marker>                                markers = map->get_obelisk_markers(color);
	t_map_point_2d                                             size;
	int                                                        i;

	if (markers.size() > 0)
	{
		for (std::list<t_obelisk_marker>::iterator marker = markers.begin(); marker != markers.end(); ++marker)
		{
			center = marker->get_location();
			centers.push_back(center);
			radii.push_back(marker->get_radius());
		}
		size = t_map_point_2d(1, 1);
	}
	else
	{
		size = get_footprint().get_size();
		center = map->get_object_pos(m_map_id);
		centers.push_back(center);
		radii.push_back(k_default_radius);
	}
	for (i = 0; i < centers.size(); i++)
	{
		int extent = (radii[i] + 0.5) * 0.5;
		int row;
		int column;

		for (row = -extent; row < size.row + extent; row++)
		{
			for (column = -extent; column < size.column + extent; column++)
			{
				int j;

				for (j = 0; j < 8; j++)
				{
					point = centers[i];
					point += t_map_point_2d(row, column);
					if (!map->is_valid(point))
						continue;
					if (!map->get_adv_tile(point).is_land())
						continue;
					if (distance(point - centers[i]) > radii[i])
						continue;

					t_adventure_tile& tile = map->get_adv_tile(t_level_map_point_2d(point.row, point.column, centers[i].level));
					t_terrain_type    terrain = tile.get_terrain();

					if (terrain == k_terrain_volcanic || terrain == k_terrain_lava)
						continue;
					if (tile.blocks_army(army->get_creatures(), *map, false, k_path_search_0))
						continue;

					bool found = false;
					int  k = tile.get_intersecting_object_count();

					while (k-- > 0)
					{
						int                            id = tile.get_intersecting_object_id(k);
						t_stationary_adventure_object* object
							= dynamic_cast<t_stationary_adventure_object*>(&map->get_adv_object(id));

						if (object == 0)
							continue;

						t_qualified_adv_object_type type = object->get_type();

						if (type.get() == k_adv_object_decorative && object->get_major_subtype() == 6)
						{
							decoration_positions.push_back(map->get_object_pos(id));
							decorations.push_back(object);
							found = true;
							break;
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
			candidates.push_back(decoration_positions[index]);
		}
		else
			candidates.push_back(army->get_position());
	}

	t_level_map_point_2d position = candidates[random(candidates.size())];

	map->set_obelisk_artifact_position(color, position);
}

VA(0x0044a410, 0x20)
void t_adv_obelisk::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_stationary_adventure_object::place(map, point);
	map.add_obelisk(*this);
}

VA(0x0044a430, 0x91)
float t_adv_obelisk::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int distance) const
{
	if (m_visited[army.get_owner_number()])
		return 0;

	t_player*        player = army.get_owner();
	t_adventure_map* map = army.get_map();
	t_obelisk_color  color = static_cast<t_obelisk_color>(get_major_subtype());

	return player->ai_get_artifact_value(k_artifact_relic) / (player->get_obelisk_count(color) + 1);
}
