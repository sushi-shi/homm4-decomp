#include "precompiled.h"

#include "adv_actor_model.h"

#include <assert.h>

#include "actor_model_functions.h"
#include "actor_sequence.h"
#include "actor_sequence_cache.h"
#include "tile_size.h"
#include "va.h"

VA(0x00428940, 0x7)
t_actor_model_base::~t_actor_model_base()
{
}

// Dead in retail (never called).
t_adv_actor_model::t_adv_actor_model(t_adv_actor_model const& other)
	: t_actor_model<t_adv_actor_model_definition>(other)
{
}

VA(0x00428b30, 0x116)
t_adv_actor_model::t_adv_actor_model(t_cached_ptr<t_adv_actor_model_definition> definition)
	: t_actor_model<t_adv_actor_model_definition>(definition)
{
}

VA(0x00428c50, 0xe4)
t_adv_actor_model::~t_adv_actor_model()
{
}

// Dead in retail (never called).
t_adv_actor_model& t_adv_actor_model::operator=(t_adv_actor_model const& other)
{
	t_actor_model<t_adv_actor_model_definition>::operator=(other);
	return *this;
}

VA(0x00428d40, 0x12)
t_map_point_2d t_adv_actor_model::get_size() const
{
	return t_map_point_2d(get_footprint_size(), get_footprint_size());
}

bool t_adv_actor_model::are_any_cells_flat() const
{
	return false;
}

bool t_adv_actor_model::are_any_cells_impassable() const
{
	return false;
}

bool t_adv_actor_model::is_cell_flat(t_map_point_2d const& point) const
{
	return false;
}

bool t_adv_actor_model::is_cell_impassable(t_map_point_2d const& point) const
{
	return false;
}

VA(0x00428d60, 0x20)
bool t_adv_actor_model::is_left_edge_trigger(t_map_point_2d const& point) const
{
	return point.column == 0 || point.column == get_footprint_size();
}

VA(0x00428d80, 0x1f)
bool t_adv_actor_model::is_right_edge_trigger(t_map_point_2d const& point) const
{
	return point.row == 0 || point.row == get_footprint_size();
}

VA(0x00428da0, 0x5)
bool t_adv_actor_model::is_trigger_cell(t_map_point_2d const& point) const
{
	return true;
}

VA(0x00428db0, 0x38)
t_abstract_cache<t_actor_sequence> t_adv_actor_model::get_cache(std::string const& name, t_screen_point const& offset) const
{
	return get_actor_sequence_cache(name, offset);
}

VA(0x00428df0, 0x146)
t_cached_ptr<t_actor_sequence> t_adv_actor_model::get_sequence_ptr(t_adv_actor_action_id action, t_direction direction) const
{
	assert(action >= 0 && action < k_adv_actor_action_count);
	assert(direction >= 0 && direction < k_direction_count);

	t_sequence_info& info = m_sequence_info[action][direction];

	if (!info.is_loaded)
	{
		info.sequence = get_sequence_cache(action, direction).get();
		info.is_loaded = true;
	}
	return info.sequence;
}

template class t_actor_model<t_adv_actor_model_definition>;
