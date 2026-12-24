// What the computer player remembers of an army during its turn.
//
// Evidence: the constructor (inline in 0x0063F3C0), start_turn (inline in 0x00642380) and the assignment (inline in
// 0x006424B0) have the members. The debug build has the names of the functions; which of the three flags is which, and
// what the members called unknown are, is not known.
#ifndef AI_ARMY_DATA_CACHE_H
#define AI_ARMY_DATA_CACHE_H

#include <limits>
#include <list>

#include "adv_map_point.h"
#include "counted_object.h"

class t_town;

class t_ai_army_data_cache : public t_counted_object
{
public:
	t_ai_army_data_cache()
		: m_bounty(0), m_unknown_c(false), m_unknown_d(false), m_unknown_e(false), m_nearest_town(0),
		  m_nearest_town_distance(-1), m_urgent_target(false), m_unknown_2c(-1), m_unknown_40(false)
	{
	}

	float get_bounty() const
	{
		return m_bounty;
	}
	void inc_threat(t_town* town)
	{
		m_threats.push_back(town);
	}
	void start_turn()
	{
		m_unknown_e = false;
		m_unknown_c = false;
		m_unknown_d = false;
		m_unknown_2c = -1;
		m_unknown_30 = 0;
		m_threats.clear();
		m_urgent_target = false;
		m_unknown_40 = false;
		m_nearest_town = 0;
		m_nearest_town_distance = std::numeric_limits<int>::max();
		m_bounty = 0;
	}

private:
	float              m_bounty;
	bool               m_unknown_c;
	bool               m_unknown_d;
	bool               m_unknown_e;
	t_town*            m_nearest_town;
	int                m_nearest_town_distance;
	bool               m_urgent_target;
	t_adv_map_point    m_target;
	int                m_unknown_2c;
	int                m_unknown_30;
	std::list<t_town*> m_threats; // the towns that the army threatens
	bool               m_unknown_40;
};

#endif
