// An altar teaches one hero of an army more of one primary skill and then goes away. The map can
// have an altar of chance, which may take the alignment of a player or of a town.
//
// Evidence: the constructors, write and read_from_map have all members.
#ifndef ADV_ALTAR_H
#define ADV_ALTAR_H

#include <bitset>
#include <string>

#include "linkage_data.h"
#include "owned_adv_object.h"
#include "skill_type.h"

class t_hero;

class t_adv_altar : public t_stationary_adventure_object
{
public:
	t_adv_altar(std::string const& model_name, t_qualified_adv_object_type const& type);
	t_adv_altar(t_skill_type skill);

	virtual void  activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                               t_adventure_frame* frame);
	virtual float ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual bool  read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool  write(std::streambuf& stream) const;

protected:
	void select_skill_for_computer(t_army& army);

private:
	t_skill_type m_skill; // a primary skill
}; // SIZE(t_adv_altar, 0x5c)

class t_random_altar : public t_stationary_adventure_object
{
public:
	t_random_altar(std::string const& model_name);

	virtual void place(t_adventure_map& map, t_adv_map_point const& point);
	virtual bool preplacement(t_adventure_map& map, int pass);
	virtual bool read_from_map(std::streambuf& stream, t_progress_handler* handler);

private:
	std::bitset<k_primary_skill_count> m_skills; // that the map allows
	t_linkage_data                     m_linkage_data;
	t_skill_type                       m_skill; // the one of chance
}; // SIZE(t_random_altar, 0x7c)

// The first skill that the hero can learn next out of those that belong to a
// primary skill, or k_skill_none.
t_skill_type hero_can_learn_more_skill(t_skill_type primary_skill, t_hero const* hero);

#endif
