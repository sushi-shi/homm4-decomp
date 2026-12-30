#include "precompiled.h"

#include "ownable_event.h"

#include "event_player_type.h"
#include "player.h"
#include "streambuf_bitset.h"

namespace
{

// All four kinds of events have had only one version in the map files.
int const k_map_format_version = 0;

// The versions of the two parts of an event, by the version of the event.

inline int to_built_in_event_special_base_map_format_version(int)
{
	return 0;
}

inline int to_built_in_event_standard_base_map_format_version(int)
{
	return 0;
}

inline int to_timed_event_special_base_map_format_version(int)
{
	return 0;
}

inline int to_timed_event_standard_base_map_format_version(int)
{
	return 0;
}

inline int to_triggerable_event_special_base_map_format_version(int)
{
	return 0;
}

inline int to_triggerable_event_standard_base_map_format_version(int)
{
	return 0;
}

inline int to_continuous_event_special_base_map_format_version(int)
{
	return 0;
}

inline int to_continuous_event_standard_base_map_format_version(int)
{
	return 0;
}

} // namespace

VA(0x007d2d70, 0x6d)
bool t_ownable_event::ownership_test(t_player const* owner) const
{
	if (owner == NULL)
		return m_players.test(k_player_gray);
	if (owner->is_computer())
	{
		if (!m_computer_players)
			return false;
	}
	else
	{
		if (!m_human_players)
			return false;
	}
	return m_players.test(owner->get_color());
}

VA(0x007d2de0, 0x100)
bool t_ownable_event::read(std::streambuf& stream, int version)
{
	m_players = get_bitset<k_player_color_count>(stream);
	m_human_players = get<signed char>(stream) != 0;
	m_computer_players = get<signed char>(stream) != 0;
	return true;
}

// Evidence: every caller has it inline, so the linker dropped its own copy.
bool t_ownable_event::read_from_map(std::streambuf& stream, int map_format_version)
{
	m_players = get_bitset<k_player_color_count>(stream);

	std::bitset<k_event_player_type_count> player_types = get_bitset<k_event_player_type_count>(stream);

	m_human_players = player_types[k_event_player_human];
	m_computer_players = player_types[k_event_player_computer];
	return true;
}

VA(0x007d2ee0, 0xe5)
bool t_ownable_event::write(std::streambuf& stream) const
{
	put_bitset(stream, m_players);
	put<signed char>(stream, m_human_players);
	put<signed char>(stream, m_computer_players);
	return true;
}

VA(0x007d2fd0, 0x164)
bool t_ownable_built_in_event::read_from_map(std::streambuf& stream)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_map_format_version)
		return false;
	return t_discrete_event::read_from_map(stream, to_built_in_event_standard_base_map_format_version(version))
	    && t_ownable_event::read_from_map(stream, to_built_in_event_special_base_map_format_version(version));
}

VA(0x007d3140, 0x143)
bool t_ownable_timed_event::read(std::streambuf& stream, int version)
{
	if (!t_timed_event::read(stream, version) || !t_ownable_event::read(stream, version))
		return false;
	m_has_executed = get<signed char>(stream) != 0;
	return true;
}

VA(0x007d3290, 0x164)
bool t_ownable_timed_event::read_from_map(std::streambuf& stream)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_map_format_version)
		return false;
	return t_timed_event::read_from_map(stream, to_timed_event_standard_base_map_format_version(version))
	    && t_ownable_event::read_from_map(stream, to_timed_event_special_base_map_format_version(version));
}

VA(0x007d3400, 0x123)
bool t_ownable_timed_event::write(std::streambuf& stream) const
{
	if (!t_timed_event::write(stream) || !t_ownable_event::write(stream))
		return false;
	put<signed char>(stream, m_has_executed);
	return true;
}

VA(0x007d3530, 0x164)
bool t_ownable_triggerable_event::read_from_map(std::streambuf& stream)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_map_format_version)
		return false;
	return t_triggerable_event::read_from_map(stream, to_triggerable_event_standard_base_map_format_version(version))
	    && t_ownable_event::read_from_map(stream, to_triggerable_event_special_base_map_format_version(version));
}

VA(0x007d36a0, 0x143)
bool t_ownable_continuous_event::read(std::streambuf& stream, int version)
{
	if (!t_continuous_event::read(stream, version) || !t_ownable_event::read(stream, version))
		return false;
	m_run_only_during_owners_turn = get<signed char>(stream) != 0;
	return true;
}

VA(0x007d37f0, 0x18d)
bool t_ownable_continuous_event::read_from_map(std::streambuf& stream)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_map_format_version)
		return false;
	if (!t_continuous_event::read_from_map(stream, to_continuous_event_standard_base_map_format_version(version)))
		return false;
	m_run_only_during_owners_turn = get<unsigned char>(stream) != 0;
	return t_ownable_event::read_from_map(stream, to_continuous_event_special_base_map_format_version(version));
}

VA(0x007d3980, 0x123)
bool t_ownable_continuous_event::write(std::streambuf& stream) const
{
	if (!t_continuous_event::write(stream) || !t_ownable_event::write(stream))
		return false;
	put<signed char>(stream, m_run_only_during_owners_turn);
	return true;
}
