// Shows recorded events of the adventure map, one after the other.
#ifndef ADVENTURE_EVENT_PLAYBACK_BASE_H
#define ADVENTURE_EVENT_PLAYBACK_BASE_H

#include <string>

#include "fixed_ints.h"
#include "counted_object.h"
#include "handler.h"
#include "idle_processor.h"

class t_adventure_event_base;
class t_adventure_map;

class t_adventure_event_playback_base : public t_counted_object, public t_idle_processor
{
public:
	t_adventure_event_playback_base(t_adventure_map* map, t_handler handler);

	virtual void        adventure_event_finished(t_adventure_event_base* event);
	virtual std::string get_cannot_act_text() const = 0; // for a player who tries to act meanwhile
	virtual i32         get_player_number() const = 0;   // whose turn is shown
	virtual bool        can_be_stopped() const = 0;
	virtual bool        is_playing() const = 0;
	virtual bool        can_be_paused() const = 0;
	virtual void        start();
	virtual void        stop();
	virtual void        pause();
	virtual void        resume();
	virtual void        play_event(t_adventure_event_base* event);

protected:
	t_handler        m_handler; // called after the last event
	t_adventure_map* m_map;
};

#endif
