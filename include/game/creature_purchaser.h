// What the computer hires with the funds of a player. It tries every offer on copies of the
// armies, takes the one that is worth most for its price, and goes on until nothing is
// worth its price any more.
//
// Evidence: the debug map has the class and its functions, the three constructors (0x004874b0,
// 0x00487820, 0x004879e0) and the destructor have all members. The names of the members are ours.
#ifndef CREATURE_PURCHASER_H
#define CREATURE_PURCHASER_H

#include <map>
#include <vector>

#include "counted_ptr.h"
#include "creature_array.h"
#include "creature_type.h"
#include "default_heroes.h"
#include "hero.h"
#include "material_array.h"
#include "owned_ptr.h"
#include "production_option.h"
#include "town_building.h"

class t_adv_dwelling;
class t_adventure_map;
class t_player;
class t_town;

class t_creature_purchaser
{
public:
	// The creatures that the army cannot take go to the other one, if there is one.
	t_creature_purchaser(t_town const& town, t_creature_array const& army, t_creature_array const* other, bool can_build,
	                     bool can_hire_heroes);
	t_creature_purchaser(t_town const& town); // for the garrison
	t_creature_purchaser(t_adv_dwelling const& dwelling, t_creature_array const& army);
	virtual ~t_creature_purchaser();

	void                    apply_charges(t_town& town);
	t_material_array const& get_cost() const;
	void                    go_shopping(t_town& town, t_creature_array& army, t_creature_array* other, bool pay_later);
	void                    go_shopping(t_adv_dwelling& dwelling, t_creature_array& army);
	float                   query_shopping_value(); // what the best purchases are worth

protected:
	virtual void calculate_town_purchase_options(t_town const& town);
	virtual void execute_best_purchase(std::vector<t_production_option>::iterator option, int index, int count, int day);

	void  calculate_dwelling_purchase_options(t_adv_dwelling const& dwelling);
	void  calculate_tavern_options(t_town const& town);
	float do_best_purchase(); // returns what it is worth, 0 if there is none
	void  save_cost();

private:
	t_owned_ptr<t_creature_array>                 m_army; // copies
	t_material_array                              m_cost; // of all purchases
	std::map<t_creature_type, int>                m_hired_creatures;
	int                                           m_discount; // in percent
	bool                                          m_can_hire_heroes;
	t_material_array                              m_funds; // that are left
	std::vector<t_default_hero>                   m_default_heroes; // the options have used them already
	std::vector<t_counted_ptr<t_creature_stack> > m_stacks; // keep the heroes of the options
	t_adventure_map*                              m_map;
	std::vector<t_production_option>              m_options;
	t_player*                                     m_player;
	t_creature_array const*                       m_original_army;
	t_creature_array const*                       m_original_other;
	t_owned_ptr<t_creature_array>                 m_other;
	bool                                          m_has_built; // the town cannot build any more today
	t_town_building                               m_building; // to be built, or k_building_none
	t_hero*                                       m_hero; // to be hired
	bool                                          m_uses_discretionary_funds;
}; // SIZE(t_creature_purchaser, 0xac)

#endif
