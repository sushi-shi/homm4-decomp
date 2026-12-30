#include "precompiled.h"

#include "adventure_event_playback_base.h"

#include "adventure_events_base.h"
#include "adventure_map.h"
#include "tile_size.h"

t_adventure_event_playback_base::t_adventure_event_playback_base(t_adventure_map* map, t_handler handler)
	: t_idle_processor(1, k_minimum_idle_delay), m_handler(handler), m_map(map)
{
}

void t_adventure_event_playback_base::start()
{
	resume_idle_processing();
}

void t_adventure_event_playback_base::play_event(t_adventure_event_base* event)
{
	suspend_idle_processing();
	event->set_playback(this);
	event->execute_event(m_map, m_map->get_event_header());
	resume_idle_processing();
}

void t_adventure_event_playback_base::stop()
{
	suspend_idle_processing();
}

void t_adventure_event_playback_base::adventure_event_finished(t_adventure_event_base* event)
{
}

void t_adventure_event_playback_base::pause()
{
}

void t_adventure_event_playback_base::resume()
{
}
