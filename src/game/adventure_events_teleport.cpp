#include "precompiled.h"

#include "adventure_events_teleport.h"

#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "army.h"
#include "player.h"
#include "streambuf_adv_map_point.h"
#include "streambuf_operators.h"
#include "tile_size.h"

VA(0x0049d3d0, 0x2f)
t_adventure_event_teleport::t_adventure_event_teleport()
	: t_adventure_event_base(k_adventure_event_teleport)
{
}

VA(0x0049d470, 0x6c)
t_adventure_event_teleport::t_adventure_event_teleport(t_adventure_object* object, t_adv_map_point from,
                                                       t_level_map_point_2d to)
	: t_adventure_event_base(k_adventure_event_teleport)
{
	m_global_id = object->get_global_id();
	m_from = from;
	m_to = to;
}

VA(0x0049d4e0, 0xbb)
void t_adventure_event_teleport::execute_event(t_adventure_map* map, t_saved_game_header const& header)
{
	t_adventure_object* object = map->get_adventure_object_with_gid(m_global_id);
	t_army*             army = dynamic_cast<t_army*>(object);

	if (army == NULL)
		return;

	t_level_map_point_2d position = army->get_position(); // Dead in retail (never used)

	army->move(m_to);
	if (army->is_visible_to(map->get_local_player().get_team()))
		map->get_map_window()->center_view(army->get_position());
}

VA(0x0049d5a0, 0x3b)
void t_adventure_event_teleport::undo_event(t_adventure_map* map, t_saved_game_header const& header)
{
	t_adventure_object* object = map->get_adventure_object_with_gid(m_global_id);
	t_army*             army = dynamic_cast<t_army*>(object);

	if (army == NULL)
		return;
	army->teleport(m_from);
}

VA(0x0049d5e0, 0x22e)
bool t_adventure_event_teleport::read(std::streambuf& stream, int version)
{
	if (version >= k_saved_game_version_with_bridges_in_events)
		stream >> m_from;
	else
	{
		t_level_map_point_2d point;

		stream >> point;
		// Retail bug: the cast makes a copy, so an event of an old file does not know
		// where the army came from.
		static_cast<t_level_map_point_2d>(m_from) = point;
	}
	stream >> m_to;
	return t_adventure_event_base::read(stream, version);
}

VA(0x0049d810, 0x171)
bool t_adventure_event_teleport::write(std::streambuf& stream)
{
	stream << m_from;
	stream << m_to;
	return t_adventure_event_base::write(stream);
}
