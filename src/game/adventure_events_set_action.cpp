#include "precompiled.h"

#include "adventure_events_set_action.h"

#include "adventure_map.h"
#include "army.h"
#include "game_time.h"
#include "streambuf_operators.h"
#include "tile_size.h"
#include "va.h"

namespace
{
	int const k_duration = 50; // in milliseconds
}

VA(0x0049c7f0, 0x22)
t_adventure_event_set_action::t_adventure_event_set_action()
	: t_adventure_event_base(k_adventure_event_set_action)
{
	m_action = t_adv_actor_action_id(0);
}

VA(0x0049c890, 0x2e)
t_adventure_event_set_action::t_adventure_event_set_action(t_actor* actor, t_adv_actor_action_id action)
	: t_adventure_event_base(k_adventure_event_set_action)
{
	m_object_id = actor->get_global_id();
	m_action = action;
}

VA(0x0049c8c0, 0x45)
void t_adventure_event_set_action::execute_event(t_adventure_map* map, t_saved_game_header const& header)
{
	t_adventure_object* object = map->get_adventure_object_with_gid(m_object_id);
	t_army* army = dynamic_cast<t_army*>(object);

	if (army != 0)
	{
		army->set_action(m_action);
		m_end_time = get_time() + k_duration;
	}
}

void t_adventure_event_set_action::undo_event(t_adventure_map* map, t_saved_game_header const& header)
{
}

VA(0x0049c910, 0x52)
bool t_adventure_event_set_action::read(std::streambuf& stream, int version)
{
	m_action = static_cast<t_adv_actor_action_id>(get<int>(stream));
	return t_adventure_event_base::read(stream, version);
}

VA(0x0049c970, 0x45)
bool t_adventure_event_set_action::write(std::streambuf& stream)
{
	put(stream, m_action);
	return t_adventure_event_base::write(stream);
}
