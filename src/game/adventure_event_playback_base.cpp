#include "precompiled.h"

#include "adventure_event_playback_base.h"

#include "adventure_events_base.h"
#include "adventure_map.h"
#include "tile_size.h"
#include "va.h"

VA(0x00498de0, 0x97)
t_adventure_event_playback_base::t_adventure_event_playback_base(t_adventure_map* map, t_handler handler)
	: t_idle_processor(1, 20), m_handler(handler), m_map(map)
{
}

VA(0x00498f10, 0x8)
void t_adventure_event_playback_base::start()
{
	resume_idle_processing();
}

VA(0x00498f20, 0x3e)
void t_adventure_event_playback_base::play_event(t_adventure_event_base* event)
{
	suspend_idle_processing();
	event->set_playback(this);
	event->execute_event(m_map, m_map->get_event_header());
	resume_idle_processing();
}

VA(0x00498f60, 0x8)
void t_adventure_event_playback_base::stop()
{
	suspend_idle_processing();
}
