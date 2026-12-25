// An army visited an object that shows a part of the map.
#ifndef ADVENTURE_EVENTS_VISIBLITY_H
#define ADVENTURE_EVENTS_VISIBLITY_H

#include "adv_map_point.h"
#include "adventure_events_base.h"
#include "direction.h"

class t_army;

class t_adventure_event_visiblity : public t_adventure_event_base
{
public:
	t_adventure_event_visiblity();
	t_adventure_event_visiblity(t_army* army, t_adv_map_point const& point, t_direction direction, t_adventure_object* object);

	virtual void execute_event(t_adventure_map* map, t_saved_game_header const& header);
	virtual bool read(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream);
	virtual void undo_event(t_adventure_map* map, t_saved_game_header const& header);

private:
	t_direction     m_direction;
	t_adv_map_point m_point;
	unsigned int    m_remover_id;
}; // SIZE(t_adventure_event_visiblity, 0x4c)

#endif
