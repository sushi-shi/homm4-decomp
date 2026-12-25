#include "precompiled.h"

#include "ai_town_data_cache.h"

#include "adventure_object.h"
#include "ai_army_data_cache.h"
#include "creature_array.h"
#include "va.h"

VA(0x00518710, 0x140)
void t_ai_town_data_cache::inc_threat(t_town* town, t_creature_array* army)
{
	t_threat_element                        element;
	t_threat_map::value_type                value(army, element);
	std::pair<t_threat_map::iterator, bool> result = m_threats.insert(value);

	if (result.second)
	{
		army->get_ai_data_cache()->inc_threat(town);
		result.first->second.adventure_object = army->get_adventure_object();
		result.first->second.movement = army->get_movement();
	}
}

VA(0x00518850, 0x145)
void t_ai_town_data_cache::get_threat_list(std::list<t_creature_array*>& result, std::list<t_creature_array*>* moved) const
{
	result.clear();

	t_threat_map::const_iterator threat = m_threats.begin();
	t_threat_map::const_iterator end = m_threats.end();

	while (threat != end)
	{
		t_threat_element const& element = threat->second;
		t_creature_array*       army = threat->first;

		if (!army->empty())
		{
			if (moved != 0 && army->get_movement() != element.movement)
				moved->push_back(army);
			else
				result.push_back(army);
		}
		threat++;
	}
}
