// What the obelisks of a color lead to: the reward, and how many of them a player has to visit.
#include "precompiled.h"

#include "obelisk_data.h"

#include "artifact_type.h"
#include "obelisk_reward.h"
#include "streambuf_operators.h"
#include "va.h"

namespace
{
	DATA(0x0098d724)
	unsigned short const k_version = 0;

	DATA(0x009858e4)
	t_artifact_type const k_default_artifacts[k_obelisk_color_count] = {
		(t_artifact_type)231, (t_artifact_type)70, (t_artifact_type)6, (t_artifact_type)189,
		(t_artifact_type)120, (t_artifact_type)83, (t_artifact_type)193, (t_artifact_type)78,
		(t_artifact_type)180, (t_artifact_type)115, (t_artifact_type)0, (t_artifact_type)1
	};
}

VA(0x007c5fa0, 0xff)
t_obelisk_data::t_obelisk_data()
{
	clear_needed_count();
	set_reward_list_to_defaults(t_obelisk_color(0));
}

void t_obelisk_data::clear_needed_count()
{
	m_needed_count = 65535;
}

VA(0x007c60a0, 0x29a)
bool t_obelisk_data::read(t_obelisk_color color, std::streambuf& stream, int saved_game_version)
{
	if (saved_game_version >= 10)
	{
		unsigned short version = get<unsigned short>(stream);

		if (version > k_version)
			return false;
		m_needed_count = get<unsigned short>(stream);

		unsigned short count = get<unsigned short>(stream);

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

VA(0x007c6340, 0x2cb)
bool t_obelisk_data::read_from_map(t_obelisk_color color, std::streambuf& stream, int map_format_version)
{
	if (map_format_version < 13)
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

VA(0x007c6610, 0xeb)
void t_obelisk_data::set_reward_list_to_defaults(t_obelisk_color color)
{
	m_rewards.clear();
	m_rewards.push_back(new t_obelisk_reward_artifact(k_default_artifacts[color], 1));
}

VA(0x007c6700, 0xd8)
bool t_obelisk_data::write(std::streambuf& stream) const
{
	put<unsigned short>(stream, k_version);
	put<unsigned short>(stream, m_needed_count);
	put<unsigned short>(stream, m_rewards.size());

	std::vector<t_counted_ptr<t_obelisk_reward> >::const_iterator reward;

	for (reward = m_rewards.begin(); reward != m_rewards.end(); ++reward)
	{
		if (!(*reward)->write(stream))
			return false;
	}
	return true;
}
