// Something got another owner.
#ifndef ADVENTURE_EVENTS_SET_OWNER_H
#define ADVENTURE_EVENTS_SET_OWNER_H

#include "adventure_events_base.h"

class t_army;
class t_owned_adv_object;

class t_adventure_event_set_owner : public t_adventure_event_base
{
public:
	t_adventure_event_set_owner();
	t_adventure_event_set_owner(t_owned_adv_object* object, int player_number);
	t_adventure_event_set_owner(t_army* army, int player_number);

	virtual void execute_event(t_adventure_map* map, t_saved_game_header const& header);
	virtual bool read(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream);
	virtual void undo_event(t_adventure_map* map, t_saved_game_header const& header);

protected:
	enum t_object_kind
	{
		k_army = 1,
		k_owned_object
	};

	void set_owner(t_adventure_object* object, int player_number);

	// Not even the files of the events have it. Neither the debug build nor Complete names it.
	int m_unknown_34; // Dead in retail (never used)
	int m_new_owner;
	int m_old_owner;
	int m_kind; // a t_object_kind
}; // SIZE(t_adventure_event_set_owner, 0x44)

#endif
