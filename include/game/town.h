// A town. This header has only what the scripts of a map use.
#ifndef TOWN_H
#define TOWN_H

// Evidence: a script in a map may name the buildings 0 to 42.
enum t_town_building
{
	k_town_building_count = 43
};

class t_town
{
public:
	void create_building(t_town_building building);
	bool adjust_population(int dwelling, int amount);
};

#endif
