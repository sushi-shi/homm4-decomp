// The armies that threaten a town, as the computer player remembers them during its turn.
//
// Evidence: the names of the functions and of the element are those of the debug build, the members ours.
#ifndef AI_TOWN_DATA_CACHE_H
#define AI_TOWN_DATA_CACHE_H

#include <list>
#include <map>

#include "adventure_object.h"
#include "counted_ptr.h"

class t_creature_array;
class t_town;

class t_ai_town_data_cache
{
public:
	// Remembers an army and what it can still move.
	void inc_threat(t_town* town, t_creature_array* army);
	// Gives the armies, but those that moved since go into the second list if there is one.
	void get_threat_list(std::list<t_creature_array*>& result, std::list<t_creature_array*>* moved) const;

private:
	struct t_threat_element
	{
		t_counted_ptr<t_adventure_object> adventure_object;
		int                               movement;
	};
	typedef std::map<t_creature_array*, t_threat_element> t_threat_map;

	t_threat_map m_threats;
};

#endif
