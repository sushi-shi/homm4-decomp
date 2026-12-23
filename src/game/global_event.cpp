#include "precompiled.h"

#include "global_event.h"

#include "player.h"
#include "streambuf_bitset.h"
#include "va.h"

#include <assert.h>

// Every kind of event has its own version in the map files. The functions named
// to_..._map_format_version give the version of a part of the event from it.
namespace
{

namespace player_filtered_event_details
{

int const k_map_format_version = 0;

} // namespace player_filtered_event_details

namespace timed_event_details
{

int const k_map_format_version = 0;

inline int to_timed_event_map_format_version(int)
{
	return 0;
}

inline int to_player_filtered_map_format_version(int)
{
	return 0;
}

} // namespace timed_event_details

namespace triggerable_event_details
{

int const k_map_format_version = 0;

inline int to_base_map_format_version(int)
{
	return 0;
}

} // namespace triggerable_event_details

namespace continuous_event_details
{

int const k_map_format_version = 0;

inline int to_base_map_format_version(int)
{
	return 0;
}

} // namespace continuous_event_details

namespace placed_event_details
{

int const k_map_format_version = 1;
int const k_first_player_filtered_map_format_version = 1;
int const k_first_player_filtered_version = 2; // in saved games

inline int to_discrete_event_map_format_version(int)
{
	return 0;
}

inline int to_player_filtered_map_format_version(int)
{
	return 0;
}

} // namespace placed_event_details

} // namespace

// Evidence: the callers of the next three functions have them inline, so the linker dropped their own copies.
bool t_global_player_filtered_event::read(std::streambuf& stream, int version)
{
	m_players = get_bitset<k_player_color_count>(stream);
	m_human_players = get<char>(stream) != 0;
	m_computer_players = get<char>(stream) != 0;
	return true;
}

bool t_global_player_filtered_event::read_from_map(std::streambuf& stream, int map_format_version)
{
	assert(map_format_version >= 0
	       && map_format_version <= player_filtered_event_details::k_map_format_version);

	m_players = get_bitset<k_player_color_count>(stream);

	std::bitset<2> player_types = get_bitset<2>(stream);

	m_human_players = player_types[0];
	m_computer_players = player_types[1];
	return true;
}

bool t_global_player_filtered_event::write(std::streambuf& stream) const
{
	put_bitset(stream, m_players);
	put<char>(stream, m_human_players);
	put<char>(stream, m_computer_players);
	return true;
}

VA(0x00726960, 0x5d)
bool t_global_player_filtered_event::ownership_test(t_player const* player) const
{
	assert(player != 0);
	if (player->is_computer())
	{
		if (!m_computer_players)
			return false;
	}
	else
	{
		if (!m_human_players)
			return false;
	}
	return m_players[player->get_color()];
}

VA(0x007269c0, 0x121)
bool t_global_timed_event::read(std::streambuf& stream, int version)
{
	return t_timed_event::read(stream, version) && t_global_player_filtered_event::read(stream, version);
}

VA(0x00726af0, 0x164)
bool t_global_timed_event::read_from_map(std::streambuf& stream)
{
	using namespace timed_event_details;

	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_map_format_version)
		return false;
	return t_timed_event::read_from_map(stream, to_timed_event_map_format_version(version))
	    && t_global_player_filtered_event::read_from_map(stream, to_player_filtered_map_format_version(version));
}

VA(0x00726c60, 0x10b)
bool t_global_timed_event::write(std::streambuf& stream) const
{
	return t_timed_event::write(stream) && t_global_player_filtered_event::write(stream);
}

VA(0x00726d70, 0x61)
bool t_global_triggerable_event::read_from_map(std::streambuf& stream)
{
	using namespace triggerable_event_details;

	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_map_format_version)
		return false;
	return t_triggerable_event::read_from_map(stream, to_base_map_format_version(version));
}

VA(0x00726de0, 0x61)
bool t_global_continuous_event::read_from_map(std::streambuf& stream)
{
	using namespace continuous_event_details;

	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_map_format_version)
		return false;
	return t_continuous_event::read_from_map(stream, to_base_map_format_version(version));
}

VA(0x00726e50, 0x13c)
bool t_global_placed_event::read(std::streambuf& stream, int version)
{
	using namespace placed_event_details;

	return t_discrete_event::read(stream, version)
	    && (version < k_first_player_filtered_version || t_global_player_filtered_event::read(stream, version))
	    && read_string16(stream, m_name);
}

VA(0x00726f90, 0x16c)
bool t_global_placed_event::read_from_map(std::streambuf& stream)
{
	using namespace placed_event_details;

	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_map_format_version)
		return false;
	if (!t_discrete_event::read_from_map(stream, to_discrete_event_map_format_version(version)))
		return false;
	if (version >= k_first_player_filtered_map_format_version
	    && !t_global_player_filtered_event::read_from_map(stream, to_player_filtered_map_format_version(version)))
	{
		return false;
	}
	return read_string16(stream, m_name);
}

VA(0x00727100, 0x13a)
bool t_global_placed_event::write(std::streambuf& stream) const
{
	return t_discrete_event::write(stream) && t_global_player_filtered_event::write(stream)
	    && write_string16(stream, m_name);
}
