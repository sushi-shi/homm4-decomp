#include "stdafx.h"

#include "editor_obelisk_data.h"

#include "default_obelisk_rewards.h"
#include "streambuf_operators.h"

namespace
{
	unsigned short const k_version = 0;
}

VA(0x0057e830, 0x259)
bool t_editor_obelisk_data::read(t_obelisk_color color, std::streambuf& stream)
{
	if (get<unsigned short>(stream) > k_version)
		return false;
	m_has_custom_rewards = get<bool>(stream);
	m_needed_count = get<unsigned short>(stream);
	m_reward_list.clear();
	if (m_has_custom_rewards)
	{
		unsigned short count = get<unsigned short>(stream);

		while (count != 0)
		{
			t_editor_obelisk_reward reward;

			if (!reward.read(stream))
				return false;
			m_reward_list.push_back(reward);
			--count;
		}
	}
	else
		set_reward_list_to_defaults(color);
	return true;
}

VA(0x0057ea90, 0x15a)
void t_editor_obelisk_data::set_reward_list_to_defaults(t_obelisk_color color)
{
	m_reward_list.clear();

	t_editor_obelisk_reward::t_artifact_ptr const artifact(create_artifact(k_default_obelisk_artifact[color]));

	m_reward_list.push_back(t_editor_obelisk_reward(artifact, 1));
	m_has_custom_rewards = false;
}

VA(0x0057ebf0, 0xf4)
bool t_editor_obelisk_data::write(std::streambuf& stream) const
{
	put(stream, k_version);
	put(stream, m_has_custom_rewards);
	put(stream, m_needed_count);
	if (m_has_custom_rewards)
	{
		put<unsigned short>(stream, m_reward_list.size());
		for (t_reward_list::const_iterator reward = m_reward_list.begin(); reward != m_reward_list.end(); ++reward)
			if (!reward->write(stream))
				return false;
	}
	return true;
}
