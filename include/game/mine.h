// A mine, which gives its owner some material each day, and the vein from which
// a player can build one.
//
// Evidence: all functions of both classes. The names of the members are ours.
#ifndef MINE_H
#define MINE_H

#include <string>

#include "material.h"
#include "material_array.h"
#include "ownable_garrisonable_adv_object.h"
#include "two_way_facing.h"

// What a mine, a vein or an abandoned mine counts for the full length of the income bars in the
// thieves' guild. The names are ours.
int const k_gold_income = 1000;
int const k_material_income = 500;

int get_mine_production(int material); // of a day

class t_mine : public t_ownable_garrisonable_adv_object
{
public:
	t_mine(std::string const& model_name);
	t_mine(t_material material, t_two_way_facing facing);

	t_material get_material() const
	{
		return static_cast<t_material>(get_major_subtype());
	}
	int get_production(t_material material) const;
	int get_production() const;

	virtual void  activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction, t_adventure_frame* frame);
	virtual float ai_activation_value_drop(t_creature_array const& army) const;
	virtual float ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual void  destroy();
	virtual t_bitmap_cursor const& get_cursor(t_adventure_map_window const& window, t_army const* army) const;
	virtual int                    get_version() const;
	virtual void                   initialize(t_adventure_map& map);
	virtual void                   left_double_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual void on_combat_end(t_army* army, t_combat_result result, t_creature_array* losses, t_adventure_frame* frame);
	virtual void place(t_adventure_map& map, t_adv_map_point const& point);
	virtual void process_new_day();
	virtual bool read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual void read_postplacement(t_adventure_map& map);
	virtual void right_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual void set_owner(int player_number);

private:
	void visit(t_army* army, t_adventure_frame* frame, bool after_combat);

	std::string m_guards_text; // the names of the creatures that an army has just met here
}; // SIZE(t_mine, 0x100)

class t_adv_vein : public t_stationary_adventure_object
{
public:
	t_adv_vein(std::string const& model_name);

	virtual void  activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction, t_adventure_frame* frame);
	virtual float ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual void  place(t_adventure_map& map, t_adv_map_point const& point);

private:
	t_material       m_material;
	t_material_array m_cost; // of the mine
}; // SIZE(t_adv_vein, 0x78)

#endif
