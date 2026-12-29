// The shops of the adventure map that sell artifacts to the heroes: the blacksmith, and the
// conservatories, which sell parchments with spells.
//
// Evidence: the debug map has t_adv_blacksmith alone; Complete split it in two, and its type
// information names all four classes. The spells that a conservatory must sell and may sell have
// the words of the campaign editor's dialog, %required_spells_label and %potential_spells_label.
#ifndef ADV_BLACKSMITH_H
#define ADV_BLACKSMITH_H

#include <bitset>
#include <map>
#include <streambuf>
#include <string>

#include "artifact.h"
#include "bool_array.h"
#include "linkage_data.h"
#include "single_use_object.h"
#include "spell.h"
#include "town_type.h"

// Offers five potions or cheap artifacts, three better ones and a weapon.
class t_adv_blacksmith_base : public t_single_use_object
{
public:
	t_adv_blacksmith_base(std::string const& model_name);

	virtual void  activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                               t_adventure_frame* frame);
	virtual float ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual int   get_version() const;
	virtual void  place(t_adventure_map& map, t_adv_map_point const& point);
	virtual bool  read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual void  right_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual bool  write(std::streambuf& stream) const;

protected:
	enum
	{
		k_potion_count = 5,
		k_item_count = 3,
		k_weapon_count = 1
	};

	virtual void visit(t_hero* hero);
	virtual void create_items_list() = 0;

	void calculate_purchase_options(std::map<float, int>& options, t_creature_array const& army) const;

	t_artifact   m_potions[k_potion_count];
	t_artifact   m_items[k_item_count];
	t_artifact   m_weapons[k_weapon_count];
	t_bool_array m_visited; // by the players, who then know what it sells
}; // SIZE(t_adv_blacksmith_base, 0x3a8)

class t_adv_blacksmith : public t_adv_blacksmith_base
{
public:
	t_adv_blacksmith(std::string const& model_name);

protected:
	virtual void create_items_list();
}; // SIZE(t_adv_blacksmith, 0x3a8)

class t_adv_conservatory : public t_adv_blacksmith_base
{
public:
	t_adv_conservatory(std::string const& model_name);

	void set_potential_spells(std::bitset<k_spell_count> spells)
	{
		m_potential_spells = spells;
	}
	void set_required_spells(std::bitset<k_spell_count> spells)
	{
		m_required_spells = spells;
	}

	virtual bool read_from_map(std::streambuf& stream, t_progress_handler* handler);

protected:
	virtual void create_items_list();

private:
	void add_item(t_artifact*& item, t_spell spell);

	std::bitset<k_spell_count> m_potential_spells;
	std::bitset<k_spell_count> m_required_spells;
}; // SIZE(t_adv_conservatory, 0x3d8)

// Becomes a conservatory when the game starts.
class t_adv_random_conservatory : public t_stationary_adventure_object
{
public:
	t_adv_random_conservatory(std::string const& model_name);

	virtual void place(t_adventure_map& map, t_adv_map_point const& point);
	virtual bool preplacement(t_adventure_map& map, int pass);
	virtual bool read_from_map(std::streambuf& stream, t_progress_handler* handler);

private:
	t_town_type                m_alignment;
	t_linkage_data             m_linkage_data;
	std::bitset<k_spell_count> m_potential_spells;
	std::bitset<k_spell_count> m_required_spells;
}; // SIZE(t_adv_random_conservatory, 0xa8)

#endif
