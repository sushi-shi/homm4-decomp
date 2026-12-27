// An army that came to the end of its way turned to what it visits.
#ifndef ADVENTURE_EVENTS_LOOK_TRIGGER_H
#define ADVENTURE_EVENTS_LOOK_TRIGGER_H

#include "fixed_ints.h"
#include "adventure_events_base.h"
#include "direction.h"

class t_actor;

class t_adventure_event_look_trigger : public t_adventure_event_base
{
public:
	t_adventure_event_look_trigger();
	t_adventure_event_look_trigger(t_actor* actor, t_direction direction);

	virtual void execute_event(t_adventure_map* map, t_saved_game_header const& header);
	virtual bool read(std::streambuf& stream, i32 version);
	virtual bool write(std::streambuf& stream);
	virtual void undo_event(t_adventure_map* map, t_saved_game_header const& header);

private:
	t_direction m_direction;
};

#endif
