#include "precompiled.h"

#include "profile.h"

#include "format_string.h"
#include "game_time.h"

#include "va.h"

#include <algorithm>
#include <vector>
#include <windows.h>

DATA(0x00a7769c)
static bool g_profiling_is_enabled = true;

DATA(0x00ac14c8)
static std::vector<t_profile_marker*> g_markers; // those that were reached

// Dead in retail (never called).
void enable_profiling(bool enabled)
{
	g_profiling_is_enabled = enabled;
}

// Dead in retail (never called).
bool profiling_is_enabled()
{
	return g_profiling_is_enabled;
}

VA(0x007e7890, 0x180)
t_profile_marker::t_profile_marker(std::string const& label, std::string const& file_line)
{
	m_file_line = file_line;
	m_label = label;
	m_hits = 0;
	m_time_total = 0;
}

void t_profile_marker::update(long time)
{
	if (!g_profiling_is_enabled)
		return;
	if (m_hits == 0)
		g_markers.push_back(this);
	m_hits++;
	m_time_total += time;
}

VA(0x007e7a10, 0x27)
t_profile_timer::t_profile_timer(t_profile_marker& marker, bool start_now)
	: m_marker(marker)
{
	m_is_running = false;
	if (start_now)
		start();
}

VA(0x007e7a40, 0x1f2)
t_profile_timer::~t_profile_timer()
{
	stop();
}

void t_profile_timer::start()
{
	if (m_is_running)
		return;
	m_is_running = true;
	m_start_time = get_time();
}

void t_profile_timer::stop()
{
	if (!m_is_running)
		return;
	m_is_running = false;
	m_marker.update(get_time() - m_start_time);
}

class t_compare_profiles
{
public:
	bool operator()(t_profile_marker const* left, t_profile_marker const* right)
	{
		return left->get_time_total() > right->get_time_total();
	}
};

VA(0x007e7c40, 0xea)
void dump_profile_markers()
{
	int i;

	std::sort(g_markers.begin(), g_markers.end(), t_compare_profiles());
	for (i = 0; i < g_markers.size(); i++)
	{
		OutputDebugString(format_string("%50s : %7i msec, %5i hits %7i msec each: %s\n", g_markers[i]->get_file_line(), g_markers[i]->get_time_total(),
		                                g_markers[i]->get_hits(),
		                                g_markers[i]->get_time_total() / g_markers[i]->get_hits(), g_markers[i]->get_label())
		                      .c_str());
	}
}
