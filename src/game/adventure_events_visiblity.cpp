#include "precompiled.h"

#include "adventure_events_visiblity.h"

#include "adventure_map.h"
#include "adventure_map_window.h"
#include "army.h"
#include "game_time.h"
#include "shroud_removers.h"
#include "streambuf_adv_map_point.h"
#include "streambuf_operators.h"
#include "tile_size.h"
#include "va.h"

VA(0x0049ea20, 0x26)
t_adventure_event_visiblity::t_adventure_event_visiblity()
	: t_adventure_event_base(k_adventure_event_visiblity)
{
}

VA(0x0049eac0, 0x5e)
t_adventure_event_visiblity::t_adventure_event_visiblity(t_army* army, t_adv_map_point const& point, t_direction direction,
                                                         t_adventure_object* object)
	: t_adventure_event_base(k_adventure_event_visiblity)
{
	m_object_id = army->get_global_id();
	m_direction = direction;
	m_point = point;
	m_remover_id = object->get_global_id();
}

VA(0x0049eb20, 0xa2)
void t_adventure_event_visiblity::execute_event(t_adventure_map* map, t_saved_game_header const& header)
{
	t_adventure_object* object = map->get_adventure_object_with_gid(m_object_id);
	t_adventure_object* remover_object = map->get_adventure_object_with_gid(m_remover_id);

	if (object != 0 && remover_object != 0)
	{
		t_army*           army = dynamic_cast<t_army*>(object);
		t_shroud_remover* remover = dynamic_cast<t_shroud_remover*>(remover_object);

		if (army != 0 && remover != 0)
		{
			remover->do_logic(army, m_point, m_direction, army->get_map()->get_map_window()->get_frame());
			m_end_time = get_time();
		}
	}
}

void t_adventure_event_visiblity::undo_event(t_adventure_map* map, t_saved_game_header const& header)
{
}

VA(0x0049ebd0, 0x14c)
bool t_adventure_event_visiblity::read(std::streambuf& stream, int version)
{
	m_direction = static_cast<t_direction>(get<int>(stream));
	stream >> m_point;
	m_remover_id = get<unsigned int>(stream);
	return t_adventure_event_base::read(stream, version);
}

VA(0x0049ed20, 0x12f)
bool t_adventure_event_visiblity::write(std::streambuf& stream)
{
	put(stream, m_direction);
	stream << m_point;
	put(stream, m_remover_id);
	return t_adventure_event_base::write(stream);
}
