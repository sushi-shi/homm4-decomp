// A town. This header has only what the scripts of a map use.
#ifndef TOWN_H
#define TOWN_H

#include <vector>

#include "abstract_town.h"
#include "spell.h"
#include "town_building.h"

// A spell of a mage guild. The names of the members are ours.
struct t_guild_spell
{
	t_spell spell;
	bool    is_available; // the guild has the level for it
};

// A hero that the town holds, and the player that it belongs to.
struct t_town_prisoner
{
	t_counted_ptr<t_hero> hero;
	int                   player_number;
};

class t_town : public t_abstract_town
{
public:
	void create_building(t_town_building building);
	bool adjust_population(int dwelling, int amount);
	bool can_build(t_town_building building) const;
	int  get_gold_production() const;
	int  get_population(int dwelling) const;
	std::vector<t_town_prisoner>& get_prisoner_list()
	{
		return m_prisoners;
	}
	std::vector<t_town_prisoner> const& get_prisoner_list() const
	{
		return m_prisoners;
	}
	std::vector<t_guild_spell> const& get_spells() const // of the mage guild
	{
		return m_spells;
	}

private:
	char                         m_unknown_11c[0x3c];
	std::vector<t_town_prisoner> m_prisoners;
	char                         m_unknown_168[4];
	std::vector<t_guild_spell>   m_spells;
	char                         m_unknown_17c[0x20];
};

#endif
