// A town. This header has only what the scripts of a map use.
#ifndef TOWN_H
#define TOWN_H

#include "abstract_town.h"
#include "town_building.h"

class t_town : public t_abstract_town
{
public:
	void create_building(t_town_building building);
	bool adjust_population(int dwelling, int amount);
	bool can_build(t_town_building building) const;
	int  get_gold_production() const;
	int  get_population(int dwelling) const;

private:
	char m_unknown_11c[0x80];
};

#endif
