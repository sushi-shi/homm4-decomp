// Measures how much time parts of the program take.
//
// A marker is a static object at the place that is measured. A timer adds the time from its
// construction, or from start, to its destruction to a marker.
#ifndef PROFILE_H
#define PROFILE_H

#include <string>

#include "fixed_ints.h"
#include "format_string.h"

class t_profile_marker
{
public:
	t_profile_marker(std::string const& label, std::string const& file_line);

	char const* get_file_line() const
	{
		return m_file_line.c_str();
	}
	char const* get_label() const
	{
		return m_label.c_str();
	}
	i32 get_hits() const
	{
		return m_hits;
	}
	i32 get_time_total() const
	{
		return m_time_total;
	}
	void update(i32 time);

private:
	std::string m_file_line;
	std::string m_label;
	i32         m_hits;
	i32         m_time_total; // in milliseconds
};

class t_profile_timer
{
public:
	t_profile_timer(t_profile_marker& marker, bool start_now);
	~t_profile_timer();

	void start();
	void stop();

private:
	t_profile_marker& m_marker;
	u32               m_start_time;
	bool              m_is_running;
};

// Measures the rest of the block.
//
// __LINE__ is in the program. Our lines are others, so `#line` stands above each use with
// the number of the original.
#define PROFILE_BLOCK(label)                                                                                            \
	static t_profile_marker profile_marker(label, format_string("%s(%d)", __FILE__, __LINE__));                         \
	t_profile_timer         profile_timer(profile_marker, true)

void dump_profile_markers(); // shows them in the debugger, the longest time first
void enable_profiling(bool enabled);
bool profiling_is_enabled();

#endif
