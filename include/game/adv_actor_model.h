// What an army looks like on the adventure map, and the cells that it covers.
//
// Evidence: the type information of the executable has the bases and their places. Only what the units matched so far need
// is described.
#ifndef ADV_ACTOR_MODEL_H
#define ADV_ACTOR_MODEL_H

#include "actor_model.h"
#include "adv_actor_model_definition.h"
#include "footprint.h"
#include "map_point_2d.h"

class t_adv_actor_model : public t_actor_model<t_adv_actor_model_definition>, public t_footprint
{
public:
	virtual bool           are_any_cells_flat() const;
	virtual bool           are_any_cells_impassable() const;
	virtual t_map_point_2d get_size() const;
	virtual bool           is_cell_flat(t_map_point_2d const& point) const;
	virtual bool           is_cell_impassable(t_map_point_2d const& point) const;
	virtual bool           is_left_edge_trigger(t_map_point_2d const& point) const;
	virtual bool           is_right_edge_trigger(t_map_point_2d const& point) const;
	virtual bool           is_trigger_cell(t_map_point_2d const& point) const;

protected:
	virtual t_abstract_cache<t_actor_sequence> get_cache(std::string const& name, t_screen_point const& offset) const;
	virtual t_cached_ptr<t_actor_sequence>     get_sequence_ptr(t_adv_actor_action_id action, t_direction direction) const;
};

#endif
