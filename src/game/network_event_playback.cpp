#include "precompiled.h"

#include "network_event_playback.h"

#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "external_string.h"
#include "tile_size.h"
#include "va.h"

namespace
{
	DATA(0x00ac00e8)
	t_external_string const k_text_cannot_act("cannot_act_during_remote_player_turn.error");
}

VA(0x007a6fd0, 0xb0)
t_network_event_playback::t_network_event_playback(t_adventure_map* map, t_handler handler)
	: t_adventure_event_playback_base(map, handler), m_must_call_handler(false)
{
}

VA(0x007a7150, 0xc4)
void t_network_event_playback::adventure_event_finished(t_adventure_event_base* event)
{
	if (m_map != 0 && m_map->get_map_window() != 0 && m_map->get_map_window()->get_frame() != 0)
		m_map->get_map_window()->get_frame()->update_after_event();
	m_events.pop_front();
	if (m_events.empty())
	{
		if (m_must_call_handler)
		{
			m_must_call_handler = false;
			m_handler();
		}
	}
	else
	{
		m_must_call_handler = true;
		play_event(m_events.front().get());
	}
}

VA(0x007a7220, 0x34)
void t_network_event_playback::on_idle()
{
	if (m_events.empty())
	{
		if (m_must_call_handler)
		{
			m_must_call_handler = false;
			m_handler();
		}
	}
	else
	{
		m_must_call_handler = true;
		m_events.front()->update();
	}
}

VA(0x007a7260, 0xc4)
void t_network_event_playback::add_event(t_counted_ptr<t_adventure_event_base> event)
{
	bool was_empty = m_events.empty();

	m_events.push_back(event);
	if (was_empty)
	{
		m_must_call_handler = true;
		play_event(m_events.front().get());
	}
}

bool t_network_event_playback::can_be_stopped() const
{
	return false;
}

VA(0x007a7330, 0xb)
bool t_network_event_playback::is_playing() const
{
	return !m_events.empty();
}

bool t_network_event_playback::can_be_paused() const
{
	return false;
}

VA(0x007a7340, 0x14b)
std::string t_network_event_playback::get_cannot_act_text() const
{
	return k_text_cannot_act;
}

VA(0x007a7490, 0x1b)
int t_network_event_playback::get_player_number() const
{
	if (m_events.empty())
		return m_map->get_current_player_number();
	return m_events.front()->get_player_number();
}
