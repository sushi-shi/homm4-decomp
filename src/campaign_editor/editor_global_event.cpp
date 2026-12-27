#include "stdafx.h"

#include "editor_global_event.h"

#include "campaign_editor_strings.h"
#include "streambuf_bitset.h"

VA(0x0057a320, 0x19a)
t_editor_global_player_filtered_event::t_editor_global_player_filtered_event(std::streambuf& stream, int version)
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

VA(0x0057a4e0, 0x7e)
bool t_editor_global_player_filtered_event::read(std::streambuf& stream, int version)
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

VA(0x0057a560, 0x148)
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

inline t_editor_global_timed_event_base::t_editor_global_timed_event_base(std::streambuf& stream, int version)
	: t_editor_timed_event(stream, 0)
{
	if (!t_editor_global_player_filtered_event::read(stream, 0))
		throw t_editor_script_event::t_read_failure();
}

VA(0x0057a6b0, 0x1a4)
bool t_editor_global_timed_event_base::read(std::streambuf& stream, int version)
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

VA(0x0057a860, 0x30)
bool t_editor_global_timed_event_base::write(std::streambuf& stream) const
{
	return t_editor_timed_event::write(stream) && t_editor_global_player_filtered_event::write(stream);
}

// Evidence for the traits: LINK folded all but this one, so where the others stand is ours.
int t_editor_global_timed_event_traits::get_version()
{
	return 0;
}

VA(0x0057a890, 0x3)
int t_editor_global_timed_event_traits::get_base_version(int version)
{
	return version;
}

VA(0x0057a8a0, 0xd0)
t_editor_global_placed_event_base::t_editor_global_placed_event_base()
	: t_editor_named_event(k_default_placed_event_name_str)
{
}

// The filter came with version 1.
VA(0x0057a970, 0x11c)
t_editor_global_placed_event_base::t_editor_global_placed_event_base(std::streambuf& stream, int version)
	: t_editor_discrete_event(stream, 0), t_editor_named_event(k_default_placed_event_name_str)
{
	if (version >= 1 && !t_editor_global_player_filtered_event::read(stream, 0))
		throw t_editor_script_event::t_read_failure();
	if (!t_editor_named_event::read(stream, 0))
		throw t_editor_script_event::t_read_failure();
}

VA(0x0057aa90, 0x174)
bool t_editor_global_placed_event_base::read(std::streambuf& stream, int version)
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

VA(0x0057ac10, 0x3d)
bool t_editor_global_placed_event_base::write(std::streambuf& stream) const
{
	return t_editor_discrete_event::write(stream) && t_editor_global_player_filtered_event::write(stream)
	       && t_editor_named_event::write(stream);
}

int t_editor_global_placed_event_traits::get_version()
{
	return 1;
}

int t_editor_global_placed_event_traits::get_base_version(int version)
{
	return version;
}

int t_editor_global_continuous_event_traits::get_version()
{
	return 0;
}

int t_editor_global_continuous_event_traits::get_base_version(int version)
{
	return 0;
}

int t_editor_global_triggerable_event_traits::get_version()
{
	return 0;
}

int t_editor_global_triggerable_event_traits::get_base_version(int version)
{
	return 0;
}
