#include "precompiled.h"

#include "adventure_events_look_trigger.h"

#include "actor.h"
#include "adventure_map.h"
#include "game_time.h"
#include "streambuf_operators.h"
#include "tile_size.h"

namespace
{
	int const k_duration = 250; // in milliseconds
}

t_adventure_event_look_trigger::t_adventure_event_look_trigger()
	: t_adventure_event_base(k_adventure_event_look_trigger)
{
	m_direction = k_direction_northeast;
}

t_adventure_event_look_trigger::t_adventure_event_look_trigger(t_actor* actor, t_direction direction)
	: t_adventure_event_base(k_adventure_event_look_trigger)
{
	m_global_id = actor->get_global_id();
	m_direction = direction;
}

void t_adventure_event_look_trigger::execute_event(t_adventure_map* map, t_saved_game_header const& header)
{
	t_adventure_object* object = map->get_adventure_object_with_gid(m_global_id);
	t_actor*            actor = dynamic_cast<t_actor*>(object);

	if (actor == NULL)
		return;
	actor->turn_to(m_direction);
	m_end_time = get_time() + k_duration;
}

void t_adventure_event_look_trigger::undo_event(t_adventure_map* map, t_saved_game_header const& header)
{
}

bool t_adventure_event_look_trigger::read(std::streambuf& stream, int version)
{
	m_direction = get<t_direction>(stream);
	return t_adventure_event_base::read(stream, version);
}

bool t_adventure_event_look_trigger::write(std::streambuf& stream)
{
	put(stream, m_direction);
	return t_adventure_event_base::write(stream);
}
