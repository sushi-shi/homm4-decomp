// Something got another owner.
#ifndef ADVENTURE_EVENTS_SET_OWNER_H
#define ADVENTURE_EVENTS_SET_OWNER_H

#include "fixed_ints.h"
#include "adventure_events_base.h"

class t_army;
class t_owned_adv_object;

class t_adventure_event_set_owner : public t_adventure_event_base
{
public:
	t_adventure_event_set_owner();
	t_adventure_event_set_owner(t_owned_adv_object* object, i32 player_number);
	t_adventure_event_set_owner(t_army* army, i32 player_number);

	virtual void execute_event(t_adventure_map* map, t_saved_game_header const& header);
	virtual bool read(std::streambuf& stream, i32 version);
	virtual bool write(std::streambuf& stream);
	virtual void undo_event(t_adventure_map* map, t_saved_game_header const& header);

protected:
	enum t_object_kind : i32
	{
		k_army = 1,
		k_owned_object
	};

	void set_owner(t_adventure_object* object, i32 player_number);

	// Not even the files of the events have it.
	i32 m_unknown_34; // Unused
	i32 m_new_owner;
	i32 m_old_owner;
	i32 m_kind; // a t_object_kind
};

#endif
