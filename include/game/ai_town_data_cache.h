// What the computer player remembers about a town: the armies that threaten it.
//
// Evidence: the constructor (0x0089cad0) and inc_threat (0x00518710) give the layout. The debug map has the names of the
// types and functions; the names of the members are ours.
#ifndef AI_TOWN_DATA_CACHE_H
#define AI_TOWN_DATA_CACHE_H

#include <map>

#include "adventure_object.h"
#include "counted_ptr.h"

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
	bool has_threats() const
	{
		return !m_threats.empty();
	}
	void inc_threat(t_town* town, t_creature_array* army);

private:
	struct t_threat_element
	{
		t_counted_ptr<t_adventure_object> object; // keeps the army alive
		float                             value;
	};

	std::map<t_creature_array*, t_threat_element> m_threats;
	float                                         m_value_drop;
};

#endif
