// What a town of the player and a town in the editor of maps have in common.
//
// Evidence: the type information of the executable has the bases and their places. Members that nothing matched so
// far uses are not described.
#ifndef ABSTRACT_TOWN_H
#define ABSTRACT_TOWN_H

#include <bitset>

#include "abstract_grail_data_source.h"
#include "creature_array.h"
#include "owned_adv_object.h"
#include "town_building.h"
#include "town_type.h"

class t_hero;

class t_abstract_town : public t_owned_adv_object, public t_creature_array, public t_abstract_grail_data_source
{
public:
	t_creature_array& get_garrison()
	{
		return *this;
	}
	t_creature_array const& get_garrison() const
	{
		return *this;
	}
	t_town_type get_type() const
	{
		return m_type;
	}

	void add_hero_to_nobility_list(t_hero* hero);
	t_hero* get_best_nobility_hero() const;
	int  get_highest_nobility_priority() const;
	int  get_lowest_nobility_priority() const;
	int  get_nobility_bonus() const; // in percent, from the noble who governs the town
	void remove_hero_from_nobility_list(t_hero* hero);
	bool has(t_town_building building) const
	{
		return m_buildings.test(building);
	}

private:
	char                               m_unknown_a0[4];
	std::bitset<k_town_building_count> m_buildings; // that stand
	char                               m_unknown_ac[0x6c];
	t_town_type                        m_type;
};

#endif
