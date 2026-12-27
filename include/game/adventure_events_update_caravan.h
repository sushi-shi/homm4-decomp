// The state of a caravan changed.
#ifndef ADVENTURE_EVENTS_UPDATE_CARAVAN_H
#define ADVENTURE_EVENTS_UPDATE_CARAVAN_H

#include "fixed_ints.h"
#include "adventure_events_base.h"
#include "counted_ptr.h"
#include "memory_buffer.h"

class t_caravan;

class t_adventure_event_update_caravan : public t_adventure_event_base
{
public:
	t_adventure_event_update_caravan();
	t_adventure_event_update_caravan(t_caravan* caravan, t_counted_ptr<t_memory_buffer_counted> old_state,
                                  u16 old_version);
	virtual ~t_adventure_event_update_caravan();

	virtual void execute_event(t_adventure_map* map, t_saved_game_header const& header);
	virtual bool read(std::streambuf& stream, i32 version);
	virtual bool write(std::streambuf& stream);
	virtual void undo_event(t_adventure_map* map, t_saved_game_header const& header);

	bool is_unchanged() const; // both states are the same

private:
	u32                                    m_caravan_id;
	t_counted_ptr<t_memory_buffer_counted> m_new_state;
	t_counted_ptr<t_memory_buffer_counted> m_old_state;
	u16                         m_new_version;
	u16                         m_old_version;
};

#endif
