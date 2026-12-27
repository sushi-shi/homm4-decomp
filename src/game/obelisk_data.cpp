#include "precompiled.h"

#include "obelisk_data.h"

#include <limits>

#include "default_obelisk_rewards.h"
#include "obelisk_reward.h"
#include "streambuf_operators.h"

namespace
{
	u16 const k_version = 0;
}

t_obelisk_data::t_obelisk_data()
{
	clear_needed_count();
	set_reward_list_to_defaults(k_obelisk_gold);
}

void t_obelisk_data::clear_needed_count()
{
	m_needed_count = std::numeric_limits<u16>::max();
}

bool t_obelisk_data::read(t_obelisk_color color, std::streambuf& stream, i32 saved_game_version)
{
	if (saved_game_version >= 10)
	{
		u16 version = get<u16>(stream);

		if (version > k_version)
			return false;
		m_needed_count = get<u16>(stream);

		u16 count = get<u16>(stream);

		m_rewards.clear();
		m_rewards.reserve(count);
		while (count != 0)
		{
			t_counted_ptr<t_obelisk_reward> reward = t_obelisk_reward::read(stream);

			if (reward.get() == 0)
				return false;
			m_rewards.push_back(reward);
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

bool t_obelisk_data::read_from_map(t_obelisk_color color, std::streambuf& stream, i32 map_format_version)
{
	if (map_format_version < 13)
	{
		clear_needed_count();
		set_reward_list_to_defaults(color);
		return true;
	}

	u16 version = get<u16>(stream);

	if (version > k_version)
		return false;

	bool has_rewards = get<bool>(stream);

	m_needed_count = get<u16>(stream);
	if (has_rewards)
	{
		u16 count = get<u16>(stream);

		m_rewards.clear();
		m_rewards.reserve(count);
		while (count != 0)
		{
			t_counted_ptr<t_obelisk_reward> reward = t_obelisk_reward::read_from_map(stream);

			if (reward.get() == 0)
				return false;
			m_rewards.push_back(reward);
			count--;
		}
	}
	else
		set_reward_list_to_defaults(color);
	return true;
}

void t_obelisk_data::set_reward_list_to_defaults(t_obelisk_color color)
{
	m_rewards.clear();
	m_rewards.push_back(new t_obelisk_reward_artifact(k_default_obelisk_artifact[color], 1));
}

bool t_obelisk_data::write(std::streambuf& stream) const
{
	put<u16>(stream, k_version);
	put<u16>(stream, m_needed_count);
	put<u16>(stream, m_rewards.size());

	std::vector<t_counted_ptr<t_obelisk_reward> >::const_iterator reward;

	for (reward = m_rewards.begin(); reward != m_rewards.end(); ++reward)
	{
		if (!(*reward)->write(stream))
			return false;
	}
	return true;
}
