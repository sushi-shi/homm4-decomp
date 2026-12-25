// An army began another movement. The map records only that of an attack.
#ifndef ADVENTURE_EVENTS_SET_ACTION_H
#define ADVENTURE_EVENTS_SET_ACTION_H

#include "adv_actor_action.h"
#include "adventure_events_base.h"

class t_actor;

class t_adventure_event_set_action : public t_adventure_event_base
{
public:
	t_adventure_event_set_action();
	t_adventure_event_set_action(t_actor* actor, t_adv_actor_action_id action);

	virtual void execute_event(t_adventure_map* map, t_saved_game_header const& header);
	virtual bool read(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream);
	virtual void undo_event(t_adventure_map* map, t_saved_game_header const& header);

private:
	// Not even the files of the events have it. Neither the debug build nor Complete names it.
	int                   m_unknown_34; // Dead in retail (never used)
	t_adv_actor_action_id m_action;
}; // SIZE(t_adventure_event_set_action, 0x3c)

#endif
