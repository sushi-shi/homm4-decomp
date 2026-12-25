// The state of a caravan changed.
#ifndef ADVENTURE_EVENTS_UPDATE_CARAVAN_H
#define ADVENTURE_EVENTS_UPDATE_CARAVAN_H

#include "adventure_events_base.h"
#include "counted_ptr.h"
#include "memory_buffer.h"

class t_caravan;

class t_adventure_event_update_caravan : public t_adventure_event_base
{
public:
	t_adventure_event_update_caravan();
	t_adventure_event_update_caravan(t_caravan* caravan, t_counted_ptr<t_memory_buffer_counted> old_state,
	                                 unsigned short old_version);
	virtual ~t_adventure_event_update_caravan();

	virtual void execute_event(t_adventure_map* map, t_saved_game_header const& header);
	virtual bool read(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream);
	virtual void undo_event(t_adventure_map* map, t_saved_game_header const& header);

	bool is_unchanged() const; // both states are the same

private:
	unsigned long                          m_caravan_id;
	t_counted_ptr<t_memory_buffer_counted> m_new_state;
	t_counted_ptr<t_memory_buffer_counted> m_old_state;
	unsigned short                         m_new_version;
	unsigned short                         m_old_version;
}; // SIZE(t_adventure_event_update_caravan, 0x44)

#endif
