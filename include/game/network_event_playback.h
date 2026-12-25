// Shows what the other players of a network game do on the adventure map, as soon as it arrives.
//
// Evidence: the names of the functions are those of homm4-symbols, the members are ours.
#ifndef NETWORK_EVENT_PLAYBACK_H
#define NETWORK_EVENT_PLAYBACK_H

#include <list>

#include "adventure_event_playback_base.h"
#include "adventure_events_base.h"
#include "counted_ptr.h"

class t_network_event_playback : public t_adventure_event_playback_base
{
public:
	t_network_event_playback(t_adventure_map* map, t_handler handler);

	void add_event(t_counted_ptr<t_adventure_event_base> event);

	virtual void        adventure_event_finished(t_adventure_event_base* event);
	virtual std::string get_cannot_act_text() const;
	virtual int         get_player_number() const;
	virtual bool        can_be_stopped() const;
	virtual bool        is_playing() const;
	virtual bool        can_be_paused() const;

private:
	typedef std::list<t_counted_ptr<t_adventure_event_base> > t_event_list;

	virtual void on_idle();

	t_event_list m_events; // the first is shown now
	bool         m_must_call_handler;
}; // SIZE(t_network_event_playback, 0x3c)

#endif
