// The places on a map where an army of chance stands when the game begins.
#ifndef RANDOM_MONSTER_H
#define RANDOM_MONSTER_H

#include <string>

#include "fixed_ints.h"
#include "army.h"
#include "linkage_data.h"
#include "owned_adv_object.h"
#include "town_type.h"

class t_random_monster_base : public t_stationary_adventure_object
{
public:
	t_random_monster_base(std::string const& model_name);

	virtual void place(t_adventure_map& map, t_adv_map_point const& point);
	virtual bool preplacement(t_adventure_map& map, i32 pass);
	virtual bool read_from_map(std::streambuf& stream, t_progress_handler* handler);

private:
	virtual void get_default_experience_range(i32& minimum, i32& maximum) const = 0;
	virtual void get_valid_creatue_levels(i32& minimum, i32& maximum) const = 0;

	t_town_type      m_alignment; // known after preplacement
	t_linkage_data   m_linkage_data;
	t_army::t_events m_events;
	i32              m_maximum_strength; // in peasants; 0 for the range of the level
	i32              m_minimum_strength;
	t_patrol_type    m_patrol_type;
	i32              m_patrol_radius; // or k_unlimited_patrol_radius
};

// Of any level.
class t_random_random_monster : public t_random_monster_base
{
public:
	t_random_random_monster(std::string const& model_name)
		: t_random_monster_base(model_name)
	{
	}

private:
	virtual void get_default_experience_range(i32& minimum, i32& maximum) const;
	virtual void get_valid_creatue_levels(i32& minimum, i32& maximum) const;
};

// Of the level that its subtype says.
class t_random_monster : public t_random_monster_base
{
public:
	t_random_monster(std::string const& model_name)
		: t_random_monster_base(model_name)
	{
	}

	i32 get_creature_level() const // 1 to 4
	{
		return get_major_subtype() + 1;
	}

private:
	virtual void get_default_experience_range(i32& minimum, i32& maximum) const;
	virtual void get_valid_creatue_levels(i32& minimum, i32& maximum) const;
};

// Gives the army weaker creatures as company of its leader, for the experience that is left.
void add_random_helpers(t_army* army, bool in_water, i32 experience, i32 expansion);

#endif
