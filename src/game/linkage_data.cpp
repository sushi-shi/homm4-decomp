#include "precompiled.h"

#include "linkage_data.h"

#include "adventure_map.h"
#include "player.h"
#include "streambuf_operators.h"
#include "town.h"

namespace
{
	int const k_oldest_version = 0;
	int const k_version_with_town = 0;
	int const k_version_without_town = 0;
}

t_linkage_data::t_link_alignment t_linkage_data::town_type_to_link_alignment(t_town_type type)
{
	switch (type)
	{
	case k_town_life:
		return k_link_life;
	case k_town_order:
		return k_link_order;
	case k_town_death:
		return k_link_death;
	case k_town_chaos:
		return k_link_chaos;
	case k_town_nature:
		return k_link_nature;
	case k_town_might:
		return k_link_might;
	}
	return k_link_random;
}

VA(0x0075c840, 0x50)
t_town_type t_linkage_data::link_alignment_to_town_type(t_link_alignment alignment)
{
	switch (alignment)
	{
	case k_link_life:
		return k_town_life;
	case k_link_order:
		return k_town_order;
	case k_link_death:
		return k_town_death;
	case k_link_chaos:
		return k_town_chaos;
	case k_link_nature:
		return k_town_nature;
	case k_link_might:
		return k_town_might;
	}
	return k_town_none;
}

VA(0x0075c890, 0x143)
t_linkage_data::t_linkage_data(bool allow_town)
	: m_allow_town(allow_town)
{
	reset();
}

VA(0x0075c9e0, 0x100)
t_linkage_data::t_link_alignment t_linkage_data::get_link_alignment(t_adventure_map& map, int pass) const
{
	switch (m_link_type)
	{
	case k_link_none:
		return k_link_random;

	case k_link_player:
		{
			t_player* player = map.get_player(m_player_color);

			if (player == 0)
				return k_link_random;
			return town_type_to_link_alignment(player->get_alignment());
		}

	case k_link_town:
		if (pass == 0)
			return k_link_not_ready;

		t_town* town = map.get_mapped_town(m_town_name);

		if (town != 0)
		{
			t_town_type type = town->get_type();

			if (type == k_town_none || type >= k_town_type_count)
				return k_link_random;
			return town_type_to_link_alignment(type);
		}
		break;
	}
	return k_link_random;
}

VA(0x0075cae0, 0x26e)
bool t_linkage_data::read_from_map(std::streambuf& stream)
{
	int version = get<unsigned short>(stream);

	if (m_allow_town)
	{
		if (version < k_oldest_version || version > k_version_with_town)
			return false;
	}
	else
	{
		if (version < k_oldest_version || version > k_version_without_town)
			return false;
	}

	// Dead in retail (redundant): both branches above have asked it already.
	//
	// Evidence: the debug build of October 2002 has 19 bytes and one register load more here:
	// four bytes are copied, and one more test has a return of its own. With the version
	// copied and tested against either of its bounds the code of Complete and of the Chinese
	// edition stays as it is; with != or a switch it does not. Which bound, and that it is
	// the version that is copied, are guesses.
	int read_version = version;

	if (read_version > k_version_with_town)
		return false;

	std::string keyword;

	if (!read_string16(stream, keyword))
		return false;
	m_link_type = get_link_type(keyword);
	switch (m_link_type)
	{
	case k_link_none:
		m_player_color = k_player_gray;
		m_town_name.erase();
		break;

	case k_link_player:
		m_player_color = t_player_color(get<unsigned char>(stream));
		m_town_name.erase();
		break;

	case k_link_town:
		if (!m_allow_town)
			return false;
		m_player_color = k_player_gray;
		if (!read_string16(stream, m_town_name))
			return false;
		break;
	}
	return true;
}

VA(0x0075cd50, 0xea)
void t_linkage_data::reset()
{
	m_link_type = k_link_none;
	m_town_name.erase();
	m_player_color = k_player_gray;
}
