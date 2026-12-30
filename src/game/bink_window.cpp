#include "precompiled.h"

#include "bink_window.h"

#include <list>
#include <string.h>

#include "format_string.h"
#include "paint_surface.h"
#include "resource_directory.h"
#include "resource_traits.h"
#include "screen_rect.h"
#include "platform/runtime.h"

// The name of the resource file: a name that begins with the prefix counts as complete.
std::string get_bink_resource_name(std::string name)
{
	std::string result;
	char const* prefix = t_resource_traits<t_bink_wrapper>::prefix;
	i32         length = strlen(prefix);

	if (platform::strnicmp(name.c_str(), prefix, length) != 0)
		result = format_string("%s.%s.h4d", prefix, name.c_str());
	else
		result = name;
	return result;
}

t_bink_window::t_bink_window(t_screen_point origin, std::string name, std::string loop_name, t_window* parent,
                             i32 volume, bool loops, bool selects_sound_track, i32 sound_track)
	: t_idle_processor(0, k_minimum_idle_delay), t_window(k_opaque, parent), m_name(name), m_loop_name(loop_name)
{
	m_loops = loops;
	m_volume = volume;
	m_is_first_film = true;
	m_origin = origin;
	m_end_handler = NULL;
	init(t_screen_rect(origin.x, origin.y, origin.x, origin.y));

	std::string resource_name;

	if (m_loops == true && loop_name.empty() && !name.empty())
	{
		resource_name = get_bink_resource_name(m_name);
		open(resource_name, origin, volume, m_loops, selects_sound_track, sound_track);
	}
	else if (!loop_name.empty() && name.empty())
	{
		m_name = m_loop_name;
		m_loop_name = "";
		resource_name = get_bink_resource_name(m_name);
		open(resource_name, origin, volume, m_loops, selects_sound_track, sound_track);
	}
	else
	{
		resource_name = get_bink_resource_name(m_name);
		open(resource_name, origin, volume, false, selects_sound_track, sound_track);
	}
}

t_bink_window::~t_bink_window()
{
	cleanup();
}

void t_bink_window::on_animation_end()
{
	m_end_handler(this);
}

void t_bink_window::on_idle()
{
	if (!is_visible() || !is_open())
		return;
	if (!m_bink_wrapper.is_bink_open())
		return;
	m_bink_wrapper.step_bink();
	if (m_bink_wrapper.is_new_frame())
	{
		std::list<t_screen_rect> rects;

		m_bink_wrapper.get_dirty_screen_rects(rects);

		std::list<t_screen_rect>::const_iterator rect;

		for (rect = rects.begin(); rect != rects.end(); ++rect)
			invalidate(*rect);
	}
	if (m_is_first_film && m_bink_wrapper.is_finished_playing())
	{
		if (m_loop_name.size() > 0)
		{
			std::string resource_name;

			cleanup();
			resource_name = get_bink_resource_name(m_loop_name);
			open(resource_name, m_origin, m_volume, m_loops, false, 0);
		}
		m_is_first_film = false;
	}
	else if (!m_loops && m_bink_wrapper.is_finished_playing() && !m_loops)
		on_animation_end();
}

void t_bink_window::cleanup()
{
	m_bink_wrapper.cleanup();
}

void t_bink_window::on_close()
{
	cleanup();
}

bool t_bink_window::open(std::string resource_name, t_screen_point const& origin, i32 volume, bool loops,
                         bool selects_sound_track, i32 sound_track)
{
	bool result = false;

	m_bink_wrapper.set_bink_resource_name(resource_name);
	result = m_bink_wrapper.open_bink_stream(loops, volume, selects_sound_track, sound_track);

	if (result == true)
	{
		t_screen_rect rect;
		t_screen_rect bink_rect = m_bink_wrapper.get_bink_rect();

		rect.left = origin.x;
		rect.top = origin.y;
		rect.right = rect.left + bink_rect.width();
		rect.bottom = rect.top + bink_rect.height();
		move(rect);
	}
	return result;
}

void t_bink_window::paint(t_paint_surface& surface)
{
	if (m_bink_wrapper.is_bink_open() == true)
		surface.draw(surface.get_rect().top_left(), *m_bink_wrapper.get_bink_bitmap().get(), surface.get_rect());
}

bool bink_exists(std::string name)
{
	return find_resource(get_bink_resource_name(name)) != NULL;
}
