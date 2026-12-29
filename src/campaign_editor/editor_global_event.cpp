#include "precompiled.h"

#include "editor_global_event.h"

#include "campaign_editor_strings.h"
#include "streambuf_bitset.h"

t_editor_global_player_filtered_event::t_editor_global_player_filtered_event(std::streambuf& stream, i32 version)
{
	try
	{
		m_players = get_bitset<k_max_players>(stream);
		if (m_players.none())
			throw t_read_failure();
		m_player_types = get_bitset<k_event_player_type_count>(stream);
		if (m_player_types.none())
			throw t_read_failure();
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_read_failure();
	}
}

bool t_editor_global_player_filtered_event::read(std::streambuf& stream, i32 version)
{
	try
	{
		t_editor_global_player_filtered_event(stream, version).swap(*this);
	}
	catch (t_read_failure const&)
	{
		return false;
	}
	return true;
}

bool t_editor_global_player_filtered_event::write(std::streambuf& stream) const
{
	try
	{
		put_bitset(stream, m_players);
		put_bitset(stream, m_player_types);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

inline t_editor_global_timed_event_base::t_editor_global_timed_event_base(std::streambuf& stream, i32 version)
	: t_editor_timed_event(stream, 0)
{
	if (!t_editor_global_player_filtered_event::read(stream, 0))
		throw t_editor_script_event::t_read_failure();
}

bool t_editor_global_timed_event_base::read(std::streambuf& stream, i32 version)
{
	try
	{
		t_editor_global_timed_event_base(stream, version).swap(*this);
	}
	catch (t_editor_script_event::t_read_failure const&)
	{
		return false;
	}
	return true;
}

bool t_editor_global_timed_event_base::write(std::streambuf& stream) const
{
	return t_editor_timed_event::write(stream) && t_editor_global_player_filtered_event::write(stream);
}

i32 t_editor_global_timed_event_traits::get_version()
{
	return 0;
}

i32 t_editor_global_timed_event_traits::get_base_version(i32 version)
{
	return version;
}

t_editor_global_placed_event_base::t_editor_global_placed_event_base()
	: t_editor_named_event(k_default_placed_event_name_str)
{
}

// The filter came with version 1.
t_editor_global_placed_event_base::t_editor_global_placed_event_base(std::streambuf& stream, i32 version)
	: t_editor_discrete_event(stream, 0), t_editor_named_event(k_default_placed_event_name_str)
{
	if (version >= 1 && !t_editor_global_player_filtered_event::read(stream, 0))
		throw t_editor_script_event::t_read_failure();
	if (!t_editor_named_event::read(stream, 0))
		throw t_editor_script_event::t_read_failure();
}

bool t_editor_global_placed_event_base::read(std::streambuf& stream, i32 version)
{
	try
	{
		t_editor_global_placed_event_base(stream, version).swap(*this);
	}
	catch (t_editor_script_event::t_read_failure const&)
	{
		return false;
	}
	return true;
}

bool t_editor_global_placed_event_base::write(std::streambuf& stream) const
{
	return t_editor_discrete_event::write(stream) && t_editor_global_player_filtered_event::write(stream)
	       && t_editor_named_event::write(stream);
}

i32 t_editor_global_placed_event_traits::get_version()
{
	return 1;
}

i32 t_editor_global_placed_event_traits::get_base_version(i32 version)
{
	return version;
}

i32 t_editor_global_continuous_event_traits::get_version()
{
	return 0;
}

i32 t_editor_global_continuous_event_traits::get_base_version(i32 version)
{
	return 0;
}

i32 t_editor_global_triggerable_event_traits::get_version()
{
	return 0;
}

i32 t_editor_global_triggerable_event_traits::get_base_version(i32 version)
{
	return 0;
}
