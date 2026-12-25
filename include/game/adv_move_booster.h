// Places that let an army move farther: stables, an oasis and others for some days, and the lodges
// and huts with the keyword pathfinder, which make one kind of terrain easier for seven days.
//
// Evidence: the debug map has the class.
#ifndef ADV_MOVE_BOOSTER_H
#define ADV_MOVE_BOOSTER_H

#include <string>

#include "owned_adv_object.h"

struct t_level_map_point_2d;

class t_adv_move_booster : public t_stationary_adventure_object
{
public:
	t_adv_move_booster(std::string const& model_name);

	virtual void        activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                                     t_adventure_frame* frame);
	virtual float       ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual std::string get_balloon_help() const;
	// How far the army can move in addition, and for how many days.
	virtual void get_bonus(t_creature_array const& army, int& amount, int& days) const;

protected:
	void show_dialog(t_army* army, int amount, int days, t_level_map_point_2d const& point) const;
}; // SIZE(t_adv_move_booster, 0x58)

class t_adv_pathfinder : public t_adv_move_booster
{
public:
	t_adv_pathfinder(std::string const& model_name);

	virtual void activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                              t_adventure_frame* frame);
	virtual void get_bonus(t_creature_array const& army, int& amount, int& days) const;
}; // SIZE(t_adv_pathfinder, 0x58)

#endif
