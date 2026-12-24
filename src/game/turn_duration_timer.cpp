#include "precompiled.h"

#include "turn_duration_timer.h"

#include <iostream>

#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "army_mover.h"
#include "format_string.h"
#include "game_time.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "va.h"

// Not exact: the original builds the rectangle in place in both cases, and calls remove_reference for the window.
VA(0x008c8f00, 0x30c)
t_turn_duration_timer::t_turn_duration_timer(t_adventure_frame* frame)
	: t_idle_processor(0, 250), m_frame(frame), m_seconds(0), m_suspend_count(0)
{
	if (frame == 0)
		return;
	m_map = frame->get_map();
	m_last_time = get_time();

	t_screen_rect const& rect = frame->get_parent()->get_width() == 800 ? t_screen_rect(25, 25, 200, 200)
	                                                                    : t_screen_rect(70, 25, 300, 225);

	m_window = new t_text_window(get_font(rect.height()), rect, frame->get_map_window(), "", t_pixel_24(0, 0, 0), false, false);
	m_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	update_text();
}

VA(0x008c9230, 0xa9)
t_turn_duration_timer::~t_turn_duration_timer()
{
	if (m_window != 0)
	{
		m_window->close(true);
		m_window = 0;
	}
}

VA(0x008c92e0, 0x50)
void t_turn_duration_timer::on_idle()
{
	if (m_map == 0 || m_suspend_count > 0)
		return;

	unsigned long time = get_time();
	unsigned long turn_time = m_map->get_turn_time() + (time - m_last_time);

	m_last_time = time;
	m_map->set_turn_time(turn_time);
	update_text();
	if (turn_time > m_map->get_turn_duration_index())
		on_time_expired();
}

// Retail bug: the time since the last count is taken away instead of added, so each stop gives a player up to a quarter of a
// second.
VA(0x008c9330, 0x4e)
void t_turn_duration_timer::suspend(bool is_suspended)
{
	if (is_suspended)
	{
		if (m_suspend_count++ == 0 && m_map != 0)
		{
			unsigned long time = get_time();

			m_map->add_turn_time(m_last_time - time);
		}
	}
	else if (m_suspend_count > 0)
	{
		if (--m_suspend_count == 0)
			m_last_time = get_time();
	}
}

VA(0x008c9380, 0x54)
void t_turn_duration_timer::on_time_expired()
{
	if (m_frame->get_map_window()->get_object_mover() != 0)
		return; // the turn ends when the army stands
	m_suspend_count = 1;
	m_frame->force_end_turn();
}

VA(0x008c93e0, 0xd7)
void t_turn_duration_timer::update_text()
{
	if (m_map == 0)
		return;

	unsigned long time = m_map->get_turn_time();
	unsigned long duration = m_map->get_turn_duration_index();
	unsigned long seconds;

	if (time > duration)
		seconds = 0;
	else
		seconds = (duration - time) / 1000;
	if (m_seconds == seconds)
		return;

	unsigned long minutes = seconds / 60;

	m_window->set_text(format_string("%d:%02d", minutes, seconds % 60));
	m_seconds = seconds;
}
