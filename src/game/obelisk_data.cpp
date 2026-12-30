#include "precompiled.h"

#include "obelisk_data.h"

#include <limits>

#include "default_obelisk_rewards.h"
#include "map_version.h"
#include "obelisk_reward.h"
#include "saved_game_version.h"
#include "streambuf_operators.h"

namespace
{
	DATA_AT(0x0098d724)
	unsigned short const k_version = 0;
}

VA(0x007c5fa0, 0xff)
t_obelisk_data::t_obelisk_data()
{
	clear_needed_count();
	set_reward_list_to_defaults(k_obelisk_gold);
}

void t_obelisk_data::clear_needed_count()
{
	m_needed_count = std::numeric_limits<unsigned short>::max();
}

VA(0x007c60a0, 0x29a)
bool t_obelisk_data::read(t_obelisk_color color, std::streambuf& stream, int saved_game_version)
{
	if (saved_game_version >= k_saved_game_version_with_obelisk_data)
	{
		unsigned short version = get<unsigned short>(stream);

		if (version > k_version)
			return false;
		m_needed_count = get<unsigned short>(stream);

		unsigned short count = get<unsigned short>(stream);

		m_reward_list.clear();
		m_reward_list.reserve(count);
		while (count != 0)
		{
			t_counted_ptr<t_obelisk_reward> reward = t_obelisk_reward::read(stream);

			if (reward.get() == NULL)
				return false;
			m_reward_list.push_back(reward);
			count--;
		}
	}
	else
	{
		clear_needed_count();
		set_reward_list_to_defaults(color);
	}
	return true;
}

VA(0x007c6340, 0x2cb)
bool t_obelisk_data::read_from_map(t_obelisk_color color, std::streambuf& stream, int map_format_version)
{
	if (map_format_version < k_map_version_with_obelisk_data)
	{
		clear_needed_count();
		set_reward_list_to_defaults(color);
		return true;
	}

	unsigned short version = get<unsigned short>(stream);

	if (version > k_version)
		return false;

	bool has_rewards = get<bool>(stream);

	m_needed_count = get<unsigned short>(stream);
	if (has_rewards)
	{
		unsigned short count = get<unsigned short>(stream);

		m_reward_list.clear();
		m_reward_list.reserve(count);
		while (count != 0)
		{
			t_counted_ptr<t_obelisk_reward> reward = t_obelisk_reward::read_from_map(stream);

			if (reward.get() == NULL)
				return false;
			m_reward_list.push_back(reward);
			count--;
		}
	}
	else
		set_reward_list_to_defaults(color);
	return true;
}

VA(0x007c6610, 0xeb)
void t_obelisk_data::set_reward_list_to_defaults(t_obelisk_color color)
{
	m_reward_list.clear();
	m_reward_list.push_back(new t_obelisk_reward_artifact(k_default_obelisk_artifact[color], 1));
}

VA(0x007c6700, 0xd8)
bool t_obelisk_data::write(std::streambuf& stream) const
{
	put<unsigned short>(stream, k_version);
	put<unsigned short>(stream, m_needed_count);
	put<unsigned short>(stream, m_reward_list.size());

	std::vector<t_counted_ptr<t_obelisk_reward> >::const_iterator reward;

	for (reward = m_reward_list.begin(); reward != m_reward_list.end(); ++reward)
	{
		if (!(*reward)->write(stream))
			return false;
	}
	return true;
}
