#include "stdafx.h"

#include "editor_ownable_event.h"

#include "streambuf_bitset.h"

VA(0x005804e0, 0x17)
t_editor_ownable_event_base::t_editor_ownable_event_base()
{
	m_players.set();
	m_player_types.set();
}

VA(0x00580500, 0x17a)
bool t_editor_ownable_event_base::read(std::streambuf& stream, int version)
{
	t_player_set      players;
	t_player_type_set player_types;

	try
	{
		players = get_bitset<k_player_color_count>(stream);
		if (players.none())
			return false;
		player_types = get_bitset<k_event_player_type_count>(stream);
		if (player_types.none())
			return false;
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	m_players = players;
	m_player_types = player_types;
	return true;
}

VA(0x00580680, 0x148)
bool t_editor_ownable_event_base::write(std::streambuf& stream) const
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

VA(0x005807d0, 0xa8)
t_editor_ownable_continuous_event_base::t_editor_ownable_continuous_event_base(std::streambuf& stream, int version)
	: t_editor_continuous_event(stream, 0)
{
	try
	{
		m_run_only_during_owners_turn = get<unsigned char>(stream) != 0;
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_read_failure();
	}
}

VA(0x00580880, 0xef)
bool t_editor_ownable_continuous_event_base::read(std::streambuf& stream, int version)
{
	try
	{
		t_editor_ownable_continuous_event_base(stream, version).swap(*this);
	}
	catch (t_read_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x00580970, 0x9c)
bool t_editor_ownable_continuous_event_base::write(std::streambuf& stream) const
{
	if (!t_editor_continuous_event::write(stream))
		return false;
	try
	{
		put<unsigned char>(stream, m_run_only_during_owners_turn);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

// Evidence for the traits: LINK folded them. Eleven of the twelve return 0 and stand at 0x005f2bb0
// for all; the version of the continuous event's base is that of the event, a function that
// editor_global_event has at 0x0057a890. Whether the others say 0 or a number of the version cannot
// be seen as long as every version is 0. Their place here is ours.

int t_editor_ownable_built_in_event_traits::get_version()
{
	return 0;
}

int t_editor_ownable_built_in_event_traits::get_base_version(int version)
{
	return 0;
}

int t_editor_ownable_built_in_event_traits::get_ownable_version(int version)
{
	return 0;
}

int t_editor_ownable_timed_event_traits::get_version()
{
	return 0;
}

int t_editor_ownable_timed_event_traits::get_base_version(int version)
{
	return 0;
}

int t_editor_ownable_timed_event_traits::get_ownable_version(int version)
{
	return 0;
}

int t_editor_ownable_triggerable_event_traits::get_version()
{
	return 0;
}

int t_editor_ownable_triggerable_event_traits::get_base_version(int version)
{
	return 0;
}

int t_editor_ownable_triggerable_event_traits::get_ownable_version(int version)
{
	return 0;
}

int t_editor_ownable_continuous_event_traits::get_version()
{
	return 0;
}

int t_editor_ownable_continuous_event_traits::get_base_version(int version)
{
	return version;
}

int t_editor_ownable_continuous_event_traits::get_ownable_version(int version)
{
	return 0;
}
