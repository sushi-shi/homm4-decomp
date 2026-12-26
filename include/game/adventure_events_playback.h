// Shows the events of the turns before the one of the player.
#ifndef ADVENTURE_EVENTS_PLAYBACK_H
#define ADVENTURE_EVENTS_PLAYBACK_H

#include <list>

#include "adventure_event_playback_base.h"
#include "adventure_events_base.h"
#include "counted_ptr.h"
#include "creature_array.h"

class t_adventure_event_playback : public t_adventure_event_playback_base
{
public:
	t_adventure_event_playback(t_adventure_map* map, t_handler handler);

	virtual void        adventure_event_finished(t_adventure_event_base* event);
	virtual std::string get_cannot_act_text() const;
	virtual int         get_player_number() const;
	virtual bool        can_be_stopped() const;
	virtual bool        is_playing() const;
	virtual bool        can_be_paused() const;
	virtual void        start();
	virtual void        stop();
	virtual void        pause();
	virtual void        resume();
	virtual void        play_event(t_adventure_event_base* event);

private:
	typedef std::list<t_counted_ptr<t_adventure_event_base> > t_event_list;

	virtual void on_idle();

	t_event_list::const_iterator m_event; // that is shown now
	bool                         m_is_paused;
	bool                         m_must_play; // the event was due while the playback was paused
}; // SIZE(t_adventure_event_playback, 0x34)

#endif
