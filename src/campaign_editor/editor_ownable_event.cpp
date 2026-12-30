#include "editor_ownable_event.h"

#include "streambuf_bitset.h"

t_editor_ownable_event_base::t_editor_ownable_event_base()
{
	m_players.set();
	m_player_types.set();
}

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
