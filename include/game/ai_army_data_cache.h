// What the computer player remembers of an army during its turn.
#ifndef AI_ARMY_DATA_CACHE_H
#define AI_ARMY_DATA_CACHE_H

#include <limits>
#include <list>

#include "fixed_ints.h"
#include "adv_map_point.h"
#include "counted_object.h"

class t_town;

// Instead of a t_direction: the army has not wandered yet, and the first place to
// go to gives the direction.
i32 const k_no_wander_direction = -1;

class t_ai_army_data_cache : public t_counted_object
{
public:
	t_ai_army_data_cache()
		: m_bounty(0), m_is_sleeping(false), m_has_target(false), m_moved_once(false), m_nearest_town(NULL),
		  m_nearest_town_distance(-1), m_unknown_18(false), m_target_move_cost(-1), m_urgent_target(false)
	{
	}

	void clear_target()
	{
		m_has_target = false;
	}
	void compare_nearest_town(t_town* town, i32 distance)
	{
		if (distance < m_nearest_town_distance)
		{
			m_nearest_town_distance = distance;
			m_nearest_town = town;
		}
	}
	float get_bounty() const
	{
		return m_bounty;
	}
	t_town* get_nearest_town() const
	{
		return m_nearest_town;
	}
	i32 get_nearest_town_distance() const
	{
		return m_nearest_town_distance;
	}
	t_adv_map_point const& get_target() const
	{
		return m_target;
	}
	bool get_urgent_target() const // is never set
	{
		return m_urgent_target;
	}
	bool has_moved_once() const
	{
		return m_moved_once;
	}
	void increment_bounty(float amount)
	{
		m_bounty += amount;
	}
	bool is_sleeping() const
	{
		return m_is_sleeping;
	}
	void set_moved_once(bool has_moved_once)
	{
		m_moved_once = has_moved_once;
	}
	void set_sleeping(bool is_sleeping)
	{
		m_is_sleeping = is_sleeping;
	}
	void set_target(t_adv_map_point const& target, float value, i32 move_cost)
	{
		m_has_target = true;
		m_target = target;
		m_target_value = value;
		m_target_move_cost = move_cost;
	}
	void inc_threat(t_town* town)
	{
		m_threats.push_back(town);
	}
	void start_turn()
	{
		m_moved_once = false;
		m_is_sleeping = false;
		m_has_target = false;
		m_target_move_cost = -1;
		m_target_value = 0;
		m_threats.clear();
		m_unknown_18 = false;
		m_urgent_target = false;
		m_nearest_town = NULL;
		m_nearest_town_distance = std::numeric_limits<i32>::max();
		m_bounty = 0;
	}

private:
	float              m_bounty;
	bool               m_is_sleeping;
	bool               m_has_target; // Never read
	bool               m_moved_once;
	t_town*            m_nearest_town;
	i32                m_nearest_town_distance;
	bool               m_unknown_18; // Never read: always false
	t_adv_map_point    m_target;
	i32                m_target_move_cost;
	float              m_target_value; // Never read
	std::list<t_town*> m_threats;      // Never read: the towns that the army threatens
	bool               m_urgent_target;
};

#endif
