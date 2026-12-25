// The player can buy a ship there.
//
// Evidence: the debug map has the class.
#ifndef ADV_SHIPYARD_H
#define ADV_SHIPYARD_H

#include <string>

#include "adv_map_point.h"
#include "owned_scriptable_adv_object.h"
#include "town_type.h"

struct t_mouse_event;

int const k_ship_gold_cost = 1000;
int const k_ship_wood_cost = 10;

class t_adv_shipyard : public t_owned_scriptable_adv_object
{
public:
	t_adv_shipyard(std::string const& model_name)
		: t_owned_scriptable_adv_object(model_name)
	{
	}

	virtual void activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                              t_adventure_frame* frame);
	virtual void left_double_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual void on_removed();
	virtual void pathing_destination_query(t_adventure_path_point const& point, t_adventure_path_finder& finder) const;
	virtual bool preplacement(t_adventure_map& map, int pass);
	virtual bool read_from_map(std::streambuf& stream, t_progress_handler* handler);
	virtual void read_postplacement(t_adventure_map& map);

	bool find_new_ship_position(t_adv_map_point& result) const; // on the water next to the shipyard

protected:
	void build_ship(t_town_type type);
}; // SIZE(t_adv_shipyard, 0x74)

#endif
