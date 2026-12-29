#include "precompiled.h"

#include "editor_obelisk_data.h"

#include "default_obelisk_rewards.h"
#include "streambuf_operators.h"

namespace
{
	u16 const k_version = 0;
}

bool t_editor_obelisk_data::read(t_obelisk_color color, std::streambuf& stream)
{
	if (get<u16>(stream) > k_version)
		return false;
	m_has_custom_rewards = get<bool>(stream);
	m_needed_count = get<u16>(stream);
	m_rewards.clear();
	if (m_has_custom_rewards)
	{
		u16 count = get<u16>(stream);

		while (count != 0)
		{
			t_editor_obelisk_reward reward;

			if (!reward.read(stream))
				return false;
			m_rewards.push_back(reward);
			--count;
		}
	}
	else
		set_default_rewards(color);
	return true;
}

void t_editor_obelisk_data::set_default_rewards(t_obelisk_color color)
{
	m_rewards.clear();

	t_editor_obelisk_reward::t_artifact_ptr const artifact(create_artifact(k_default_obelisk_artifact[color]));

	m_rewards.push_back(t_editor_obelisk_reward(artifact, 1));
	m_has_custom_rewards = false;
}

bool t_editor_obelisk_data::write(std::streambuf& stream) const
{
	put(stream, k_version);
	put(stream, m_has_custom_rewards);
	put(stream, m_needed_count);
	if (m_has_custom_rewards)
	{
		put<u16>(stream, m_rewards.size());
		for (t_reward_list::const_iterator reward = m_rewards.begin(); reward != m_rewards.end(); ++reward)
			if (!reward->write(stream))
				return false;
	}
	return true;
}
