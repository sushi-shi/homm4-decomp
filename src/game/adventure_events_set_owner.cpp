#include "precompiled.h"

#include "adventure_events_set_owner.h"

#include "adventure_map.h"
#include "army.h"
#include "game_time.h"
#include "owned_adv_object.h"
#include "streambuf_operators.h"
#include "tile_size.h"
#include "va.h"

VA(0x0049ca70, 0x22)
t_adventure_event_set_owner::t_adventure_event_set_owner()
	: t_adventure_event_base(k_adventure_event_set_owner)
{
	m_new_owner = -1;
}

VA(0x0049cb10, 0x79)
t_adventure_event_set_owner::t_adventure_event_set_owner(t_owned_adv_object* object, int player_number)
	: t_adventure_event_base(k_adventure_event_set_owner)
{
	m_object_id = object->get_global_id();
	m_new_owner = player_number;
	m_old_owner = object->get_owner_number();
	m_kind = k_owned_object;
}

// Dead in retail (never called).
t_adventure_event_set_owner::t_adventure_event_set_owner(t_army* army, int player_number)
	: t_adventure_event_base(k_adventure_event_set_owner)
{
	m_object_id = army->get_global_id();
	m_new_owner = player_number;
	m_old_owner = army->get_owner_number();
	m_kind = k_army;
}

VA(0x0049cb90, 0x84)
void t_adventure_event_set_owner::execute_event(t_adventure_map* map, t_saved_game_header const& header)
{
	t_adventure_object* object = map->get_adventure_object_with_gid(m_object_id);

	set_owner(object, m_new_owner);
	m_end_time = get_time();
}

VA(0x0049cc20, 0x74)
void t_adventure_event_set_owner::undo_event(t_adventure_map* map, t_saved_game_header const& header)
{
	t_adventure_object* object = map->get_adventure_object_with_gid(m_object_id);

	set_owner(object, m_old_owner);
}

void t_adventure_event_set_owner::set_owner(t_adventure_object* object, int player_number)
{
	if (object == 0)
		return;

	switch (m_kind)
	{
		case k_army:
		{
			t_army* army = dynamic_cast<t_army*>(object);

			if (army == 0)
				return;
			army->set_owner(player_number);
			break;
		}

		case k_owned_object:
		{
			t_owned_adv_object* owned_object = dynamic_cast<t_owned_adv_object*>(object);

			if (owned_object == 0)
				return;
			owned_object->set_owner(player_number);
			break;
		}
	}
}

VA(0x0049cca0, 0xb6)
bool t_adventure_event_set_owner::read(std::streambuf& stream, int version)
{
	m_kind = get<int>(stream);
	m_new_owner = get<int>(stream);
	m_old_owner = get<int>(stream);
	return t_adventure_event_base::read(stream, version);
}

VA(0x0049cd60, 0x99)
bool t_adventure_event_set_owner::write(std::streambuf& stream)
{
	put(stream, m_kind);
	put(stream, m_new_owner);
	put(stream, m_old_owner);
	return t_adventure_event_base::write(stream);
}
