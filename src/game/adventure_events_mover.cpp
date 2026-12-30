#include "precompiled.h"

#include "adventure_events_mover.h"

#include "adventure_map.h"
#include "adventure_map_window.h"
#include "army.h"
#include "game_time.h"
#include "replay_mover.h"
#include "streambuf_adv_map_point.h"
#include "streambuf_operators.h"
#include "tile_size.h"

VA(0x0049aa30, 0x4b)
t_adventure_event_mover::t_adventure_event_mover()
	: t_adventure_event_base(k_adventure_event_mover)
{
}

VA(0x0049ab40, 0x263)
t_adventure_event_mover::t_adventure_event_mover(t_army* army, t_adventure_path const& path, bool only_today,
                                                 t_adv_map_point start)
	: t_adventure_event_base(k_adventure_event_mover)
{
	m_global_id = army->get_global_id();
	preprocess_path(path, army->get_position());
	if (m_path.size() == 0)
		m_is_valid = false;
	else if (m_path.size() >= 1)
	{
		m_start = start;
		m_destination = m_path[0];
		m_direction = army->get_direction();
		m_first_direction = m_path[m_path.size() - 1].direction;
	}
	m_only_today = only_today;
}

VA(0x0049ade0, 0x28)
void t_adventure_event_mover::cancel_event()
{
	if (m_mover != NULL)
		m_mover = NULL;
}

VA(0x0049ae10, 0xcd)
void t_adventure_event_mover::execute_event(t_adventure_map* map, t_saved_game_header const& header)
{
	t_adventure_object* object = map->get_adventure_object_with_gid(m_global_id);
	t_army*             army = dynamic_cast<t_army*>(object);

	if (army == NULL)
		return;
	army->set_path(m_path);
	m_mover = new t_replay_mover(map->get_map_window(), army, m_path, m_only_today);
}

VA(0x0049aee0, 0x3b)
void t_adventure_event_mover::undo_event(t_adventure_map* map, t_saved_game_header const& header)
{
	t_adventure_object* object = map->get_adventure_object_with_gid(m_global_id);
	t_army*             army = dynamic_cast<t_army*>(object);

	if (army == NULL)
		return;
	army->teleport(m_start);
}

void t_adventure_event_mover::preprocess_path(t_adventure_path const& path, t_level_map_point_2d position)
{
	int size = path.size();
	int index = -1;
	// Chosen for the match, not proven: the debug build has a local here that nothing reads and
	// that takes 8 bytes to set. `-size` and `size * 2` fit as well, and so does a global number.
	int middle = size >> 1;
	int i;

	for (i = 0; i < size; i++)
	{
		if (path[i] == position)
			index = i;
	}

	t_adventure_path::const_iterator step = path.end();

	while (size > 0)
	{
		size--;
		step--;
		if (size <= index)
			m_path.push_back(*step);
	}
}

void t_adventure_event_mover::mover_finish()
{
	m_mover = NULL;
	m_end_time = get_time();
}

VA(0x0049af20, 0x64)
void t_adventure_event_mover::update()
{
	if (m_is_finished)
		return;
	if (m_mover != NULL && m_mover->is_done() == true)
		mover_finish();
	if (m_end_time < get_time() && m_mover == NULL)
		finished();
}

VA(0x0049af90, 0x224)
bool t_adventure_event_mover::read(std::streambuf& stream, int version)
{
	if (version >= k_saved_game_version_with_bridges_in_events)
	{
		stream >> m_start;
		stream >> m_destination;
	}
	else
	{
		t_level_map_point_2d start;
		t_level_map_point_2d destination;

		stream >> start;
		stream >> destination;
		// Retail bug: the casts make copies, so an event of an old file knows
		// neither of the two places.
		static_cast<t_level_map_point_2d>(m_start) = start;
		static_cast<t_level_map_point_2d>(m_destination) = destination;
	}
	m_first_direction = get<t_direction>(stream);
	m_direction = get<t_direction>(stream);
	if (version >= k_saved_game_version_with_path_version)
		m_path.read(stream);
	else
		m_path.read(stream, k_unversioned_path);
	return t_adventure_event_base::read(stream, version);
}

VA(0x0049b1c0, 0x1f9)
bool t_adventure_event_mover::write(std::streambuf& stream)
{
	stream << m_start;
	stream << m_destination;
	put(stream, m_first_direction);
	put(stream, m_direction);
	m_path.write(stream);
	return t_adventure_event_base::write(stream);
}

VA(0x0049b3c0, 0x22)
void t_adventure_event_mover::pause()
{
	if (m_mover.get() != NULL)
		m_mover->pause();
}

VA(0x0049b3f0, 0x22)
void t_adventure_event_mover::resume()
{
	if (m_mover.get() != NULL)
		m_mover->unpause();
}
