// How many obelisks of one color a player must visit, and what the puzzle's treasure is then.
//
// Evidence: the game's class for the same part of the file is t_obelisk_data. No type information
// names this one, because it is never thrown and has no virtual function. Its name and those of
// the members are ours.
#ifndef EDITOR_OBELISK_DATA_H
#define EDITOR_OBELISK_DATA_H

#include <list>
#include <streambuf>

#include "editor_obelisk_reward.h"
#include "obelisk_color.h"

class t_editor_obelisk_data
{
public:
	typedef std::list<t_editor_obelisk_reward> t_reward_list;

	t_editor_obelisk_data()
		: m_has_custom_rewards(true), m_needed_count(k_all)
	{
	}
	t_editor_obelisk_data(t_obelisk_color color)
		: m_needed_count(k_all)
	{
		set_reward_list_to_defaults(color);
	}

	void clear_needed_count() // all are needed
	{
		m_needed_count = k_all;
	}
	unsigned short get_needed_count() const
	{
		return m_needed_count;
	}
	t_reward_list const& get_reward_list() const
	{
		return m_reward_list;
	}
	bool has_custom_rewards() const
	{
		return m_has_custom_rewards;
	}
	bool has_needed_count() const
	{
		return m_needed_count != k_all;
	}
	bool read(t_obelisk_color color, std::streambuf& stream);
	void set_reward_list_to_defaults(t_obelisk_color color);
	void set_needed_count(unsigned short count)
	{
		m_needed_count = count;
	}
	void set_reward_list(t_reward_list const& rewards)
	{
		m_has_custom_rewards = true;
		m_reward_list = rewards;
	}
	bool write(std::streambuf& stream) const;

private:
	enum
	{
		k_all = 65535
	};

	bool           m_has_custom_rewards;
	unsigned short m_needed_count; // of the obelisks; 65535 for all
	t_reward_list  m_reward_list;
}; // SIZE(t_editor_obelisk_data, 0x10)

#endif
