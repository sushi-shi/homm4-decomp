#include "precompiled.h"

#include "adventure_events_remove.h"

#include "adventure_event_functions.h"
#include "adventure_map.h"
#include "game_time.h"
#include "streambuf_operators.h"
#include "tile_size.h"

VA(0x0049c190, 0x10c)
t_adventure_event_remove::t_adventure_event_remove()
	: t_adventure_event_base(k_adventure_event_remove)
{
	m_object = new t_memory_buffer_counted(0);
	m_state = new t_memory_buffer_counted(0);
	m_has_state = false;
}

VA(0x0049c350, 0xde)
t_adventure_event_remove::t_adventure_event_remove(t_adventure_object* object, t_level_map_point_2d position)
	: t_adventure_event_base(k_adventure_event_remove)
{
	m_global_id = object->get_global_id();
	m_object = t_adventure_event_functions::create_event_buffer(object);
	m_position = position;
	m_has_state = false;
}

VA(0x0049c430, 0x162)
t_adventure_event_remove::t_adventure_event_remove(t_adventure_object* object, t_level_map_point_2d position,
                                                   t_counted_ptr<t_memory_buffer_counted> state)
	: t_adventure_event_base(k_adventure_event_remove)
{
	m_global_id = object->get_global_id();
	m_object = t_adventure_event_functions::create_event_buffer(object);
	m_state = state->clone();
	m_position = position;
	m_has_state = true;
}

VA(0x0049c5a0, 0x2f)
void t_adventure_event_remove::execute_event(t_adventure_map* map, t_saved_game_header const& header)
{
	int size = m_object->size(); // Dead in retail (never read)

	map->remove_object(m_global_id);
	m_end_time = get_time();
}

VA(0x0049c5d0, 0x6a)
void t_adventure_event_remove::undo_event(t_adventure_map* map, t_saved_game_header const& header)
{
	t_adventure_event_functions::create_and_place_adv_object(map, m_object, header);
	if (m_state.get() != NULL && m_has_state == true)
	{
		t_adventure_object* object = map->get_adventure_object_with_gid(m_global_id);

		if (object == NULL)
			return;
		t_adventure_event_functions::read_object_from_state_cache(object, m_state);
	}
}

VA(0x0049c640, 0xfa)
bool t_adventure_event_remove::read(std::streambuf& stream, int version)
{
	m_object->clear_buffer();

	int object_size = get<unsigned long>(stream);

	if (object_size != 0)
		m_object->read(stream);
	if (version >= k_saved_game_version_with_removed_states)
	{
		int state_size = get<unsigned long>(stream);

		if (state_size != 0)
			m_state->read(stream);
		m_has_state = get<bool>(stream);
	}
	return t_adventure_event_base::read(stream, version);
}

bool t_adventure_event_remove::write(std::streambuf& stream)
{
	if (m_object.get() != NULL)
	{
		put<unsigned long>(stream, 1);
		m_object->write(stream);
	}
	else
		put<unsigned long>(stream, 0);
	if (m_state.get() != NULL)
	{
		put<unsigned long>(stream, 1);
		m_state->write(stream);
	}
	else
		put<unsigned long>(stream, 0);
	put(stream, m_has_state);
	return t_adventure_event_base::write(stream);
}
