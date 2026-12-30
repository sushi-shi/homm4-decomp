#include "precompiled.h"

#include "adventure_events_playback.h"

#include "adventure_events_base.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "external_string.h"
#include "tile_size.h"

namespace
{
	DATA_AT(0x00a98378)
	t_external_string const k_text_cannot_act("cannot_act_during_replay_turn.error");
}

VA(0x0049bc00, 0x89)
t_adventure_event_playback::t_adventure_event_playback(t_adventure_map* map, t_handler handler)
	: t_adventure_event_playback_base(map, handler), m_is_paused(false), m_must_play(false)
{
}

VA(0x0049bd20, 0x3b)
void t_adventure_event_playback::start()
{
	if (m_map != NULL)
	{
		m_must_play = false;
		m_is_paused = false;
		t_adventure_event_playback_base::start();

		t_event_list const& events = m_map->get_events_list();

		m_event = events.begin();
		if (m_event != events.end())
			play_event(m_event->get());
	}
}

VA(0x0049bd60, 0x4c)
void t_adventure_event_playback::stop()
{
	t_adventure_event_playback_base::stop();
	m_must_play = false;
	m_is_paused = false;

	t_event_list const& events = m_map->get_events_list();

	if (m_event != events.end() && m_event != NULL)
		m_event->get()->cancel_event();
	m_event = events.end();
}

VA(0x0049bdb0, 0x3a)
void t_adventure_event_playback::on_idle()
{
	if (m_event == m_map->get_events_list().end())
	{
		stop();
		m_handler();
	}
	else
		m_event->get()->update();
}

VA(0x0049bdf0, 0x8e)
void t_adventure_event_playback::adventure_event_finished(t_adventure_event_base* event)
{
	if (event == NULL)
		return;
	if (m_map != NULL && m_map->get_map_window() != NULL && m_map->get_map_window()->get_frame() != NULL)
		m_map->get_map_window()->get_frame()->update_after_event();
	if (m_event->get() == event)
	{
		m_event++;
		if (m_event != m_map->get_events_list().end())
			play_event(m_event->get());
		else
		{
			stop();
			m_handler();
		}
	}
}

VA(0x0049be80, 0x1f)
void t_adventure_event_playback::play_event(t_adventure_event_base* event)
{
	if (m_is_paused)
		m_must_play = true;
	else
	{
		m_must_play = false;
		t_adventure_event_playback_base::play_event(event);
	}
}

VA(0x0049bea0, 0x24)
bool t_adventure_event_playback::is_playing() const
{
	if (m_map == NULL)
		return false;
	return m_event != m_map->get_events_list().end();
}

bool t_adventure_event_playback::can_be_stopped() const
{
	return true;
}

bool t_adventure_event_playback::can_be_paused() const
{
	return true;
}

VA(0x0049bed0, 0x32)
void t_adventure_event_playback::pause()
{
	if (!m_is_paused)
	{
		suspend_idle_processing();
		m_is_paused = true;
		if (m_event != m_map->get_events_list().end())
			m_event->get()->pause();
	}
}

VA(0x0049bf10, 0x46)
void t_adventure_event_playback::resume()
{
	if (m_is_paused)
	{
		resume_idle_processing();
		m_is_paused = false;
		if (m_event != m_map->get_events_list().end())
		{
			if (m_must_play)
				play_event(m_event->get());
			else
				m_event->get()->resume();
		}
	}
}

VA(0x0049bf60, 0x14b)
std::string t_adventure_event_playback::get_cannot_act_text() const
{
	return k_text_cannot_act;
}

VA(0x0049c0b0, 0x27)
int t_adventure_event_playback::get_player_number() const
{
	if (m_event == m_map->get_events_list().end())
		return m_map->get_current_player_number();
	return m_event->get()->get_team_turn_on();
}
