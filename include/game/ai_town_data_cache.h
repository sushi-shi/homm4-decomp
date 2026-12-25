// What the computer player remembers about a town: the armies that threaten it.
//
// Evidence: the constructor (0x0089cad0) and get_threat_list (0x00518850) give the layout. The
// debug map has the names of the types and functions; the names of the members are ours.
#ifndef AI_TOWN_DATA_CACHE_H
#define AI_TOWN_DATA_CACHE_H

#include <list>
#include <map>

#include "counted_ptr.h"

class t_adventure_object;
class t_creature_array;
class t_town;

class t_ai_town_data_cache
{
public:
	t_ai_town_data_cache()
		: m_value_drop(0)
	{
	}

	float get_value_drop() const
	{
		return m_value_drop;
	}
	bool is_threatened() const
	{
		return !m_threats.empty();
	}
	void set_value_drop(float value)
	{
		m_value_drop = value;
	}
	void start_turn()
	{
		m_threats.clear();
	}
	// Remembers an army and what it can still move.
	void inc_threat(t_town* town, t_creature_array* army);
	// Gives the armies, but those that moved since go into the second list if there is one.
	void get_threat_list(std::list<t_creature_array*>& result, std::list<t_creature_array*>* moved) const;

	struct t_threat_element
	{
		t_counted_ptr<t_adventure_object> adventure_object; // keeps the army alive
		int                               movement;
	};
	typedef std::map<t_creature_array*, t_threat_element> t_threat_map;

	t_threat_map const& get_threat_map() const
	{
		return m_threats;
	}

private:
	t_threat_map m_threats;
	float        m_value_drop; // the part of the garrison that they would destroy, 1 if it falls
};

#endif
