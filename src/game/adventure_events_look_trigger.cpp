#include "precompiled.h"

#include "adventure_events_look_trigger.h"

#include "actor.h"
#include "adventure_map.h"
#include "army.h"
#include "game_time.h"
#include "streambuf_operators.h"
#include "tile_size.h"
#include "va.h"

namespace
{
	int const k_duration = 250; // in milliseconds
}

VA(0x0049a7b0, 0x22)
t_adventure_event_look_trigger::t_adventure_event_look_trigger()
	: t_adventure_event_base(k_adventure_event_look_trigger)
{
	m_direction = t_direction(0);
}

VA(0x0049a850, 0x2e)
t_adventure_event_look_trigger::t_adventure_event_look_trigger(t_actor* actor, t_direction direction)
	: t_adventure_event_base(k_adventure_event_look_trigger)
{
	m_object_id = actor->get_global_id();
	m_direction = direction;
}

VA(0x0049a880, 0x47)
void t_adventure_event_look_trigger::execute_event(t_adventure_map* map, t_saved_game_header const& header)
{
	t_adventure_object* object = map->get_adventure_object_with_gid(m_object_id);
	t_actor* actor = dynamic_cast<t_actor*>(object);

	if (actor != 0)
	{
		actor->turn_to(m_direction);
		m_end_time = get_time() + k_duration;
	}
}

void t_adventure_event_look_trigger::undo_event(t_adventure_map* map, t_saved_game_header const& header)
{
}

VA(0x0049a8d0, 0x52)
bool t_adventure_event_look_trigger::read(std::streambuf& stream, int version)
{
	m_direction = static_cast<t_direction>(get<int>(stream));
	return t_adventure_event_base::read(stream, version);
}

VA(0x0049a930, 0x45)
bool t_adventure_event_look_trigger::write(std::streambuf& stream)
{
	put(stream, m_direction);
	return t_adventure_event_base::write(stream);
}
