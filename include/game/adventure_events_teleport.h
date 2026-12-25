// An army came to another place at once.
#ifndef ADVENTURE_EVENTS_TELEPORT_H
#define ADVENTURE_EVENTS_TELEPORT_H

#include "adv_map_point.h"
#include "adventure_events_base.h"

class t_adventure_event_teleport : public t_adventure_event_base
{
public:
	t_adventure_event_teleport();
	t_adventure_event_teleport(t_adventure_object* object, t_adv_map_point from, t_level_map_point_2d to);

	virtual void execute_event(t_adventure_map* map, t_saved_game_header const& header);
	virtual bool read(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream);
	virtual void undo_event(t_adventure_map* map, t_saved_game_header const& header);

private:
	t_adv_map_point      m_from;
	t_level_map_point_2d m_to;
}; // SIZE(t_adventure_event_teleport, 0x50)

#endif
