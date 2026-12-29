// What an army looks like on the adventure map, and the cells that it covers.
//
// Evidence: the type information of the executable has the bases and their places.
#ifndef ADV_ACTOR_MODEL_H
#define ADV_ACTOR_MODEL_H

#include "actor_model.h"
#include "actor_sequence.h"
#include "adv_actor_model_definition.h"
#include "footprint.h"
#include "map_point_2d.h"
#include "tile_size.h"

class t_adv_actor_model : public t_actor_model<t_adv_actor_model_definition>, public t_footprint
{
public:
	t_adv_actor_model(t_adv_actor_model const& other);
	t_adv_actor_model(t_cached_ptr<t_adv_actor_model_definition> definition);
	virtual ~t_adv_actor_model();

	t_adv_actor_model& operator=(t_adv_actor_model const& other);

	t_screen_point const& get_flag_offset() const
	{
		return get_definition().get_flag_offset();
	}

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

private:
	struct t_sequence_info
	{
		t_sequence_info()
			: is_loaded(false)
		{
		}

		bool                           is_loaded;
		t_cached_ptr<t_actor_sequence> sequence; // NULL if there are no pictures
	}; // SIZE(t_sequence_info, 0xc)

	mutable t_sequence_info m_sequence_info[k_adv_actor_action_count][k_direction_count];
}; // SIZE(t_adv_actor_model, 0x5b0)

#endif
