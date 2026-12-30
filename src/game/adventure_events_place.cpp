#include "precompiled.h"

#include "adventure_events_place.h"

#include "adventure_event_functions.h"
#include "adventure_map.h"
#include "game_time.h"
#include "streambuf_operators.h"
#include "tile_size.h"

t_adventure_event_place::t_adventure_event_place()
	: t_adventure_event_base(k_adventure_event_place)
{
	m_object = new t_memory_buffer_counted(0);
}

t_adventure_event_place::t_adventure_event_place(t_adventure_object* object)
	: t_adventure_event_base(k_adventure_event_place)
{
	m_global_id = object->get_global_id();
	m_object = t_adventure_event_functions::create_event_buffer(object);
}

void t_adventure_event_place::execute_event(t_adventure_map* map, t_saved_game_header const& header)
{
	int size = m_object->size(); // Never read

	t_adventure_event_functions::create_and_place_adv_object(map, m_object, header);
	m_end_time = get_time();
}

void t_adventure_event_place::undo_event(t_adventure_map* map, t_saved_game_header const& header)
{
	map->remove_object(m_global_id);
}

bool t_adventure_event_place::read(std::streambuf& stream, int version)
{
	m_object->clear_buffer();

	int size = get<unsigned long>(stream);

	if (size != 0)
		m_object->read(stream);
	return t_adventure_event_base::read(stream, version);
}

bool t_adventure_event_place::write(std::streambuf& stream)
{
	if (m_object.get() != NULL)
	{
		put<unsigned long>(stream, 1);
		m_object->write(stream);
	}
	else
		put<unsigned long>(stream, 0);
	return t_adventure_event_base::write(stream);
}
