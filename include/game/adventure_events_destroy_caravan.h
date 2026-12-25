// A caravan arrived.
#ifndef ADVENTURE_EVENTS_DESTROY_CARAVAN_H
#define ADVENTURE_EVENTS_DESTROY_CARAVAN_H

#include "adventure_events_base.h"
#include "counted_ptr.h"
#include "memory_buffer.h"

class t_caravan;

class t_adventure_events_destroy_caravan : public t_adventure_event_base
{
public:
	t_adventure_events_destroy_caravan();
	t_adventure_events_destroy_caravan(t_caravan* caravan);
	virtual ~t_adventure_events_destroy_caravan();

	virtual void execute_event(t_adventure_map* map, t_saved_game_header const& header);
	virtual bool read(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream);
	virtual void undo_event(t_adventure_map* map, t_saved_game_header const& header);

private:
	t_counted_ptr<t_memory_buffer_counted> m_caravan;
	unsigned long                          m_caravan_id;
	unsigned short                         m_caravan_version;
}; // SIZE(t_adventure_events_destroy_caravan, 0x40)

#endif
