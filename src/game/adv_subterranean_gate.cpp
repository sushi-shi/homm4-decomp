#include "precompiled.h"

#include "adv_subterranean_gate.h"

#include <algorithm>
#include <assert.h>
#include <vector>

#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_object_global_id.h"
#include "adventure_path.h"
#include "adventure_path_finder.h"
#include "army.h"
#include "creature_array.h"
#include "map_level.h"
#include "object_registration.h"
#include "player.h"
#include "simple_dialog.h"
#include "square.h"
#include "streambuf_operators.h"

namespace
{
	int const k_version = 2;

	int to_gateway_base_save_version(int version)
	{
		if (version == 0)
			return 0;
		return 1;
	}

	DATA_AT(0x00a97efc)
	t_object_registration<t_adv_subterranean_gate> g_adv_subterranean_gate_registration(k_adv_object_subterranean_gate);
}

VA(0x0046e620, 0x16f)
t_adv_subterranean_gate::t_adv_subterranean_gate(std::string const& model_name)
	: t_gateway_base(model_name)
{
}

VA(0x0046e7c0, 0xe4)
t_adv_subterranean_gate::~t_adv_subterranean_gate()
{
}

VA(0x0046e8b0, 0x23b)
void t_adv_subterranean_gate::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                               t_adventure_frame* frame)
{
	if (army->get_owner() == NULL)
		return;
	if (m_exit.get() != NULL)
		teleport_army(*m_exit, army, frame, true, get_text("initial"));
	else
		ok_dialog(get_text("denied"), true, get_name());
}

namespace
{
	// The two gates that are nearest to each other belong together.
	struct t_gate_pair
	{
		t_gate_pair(t_counted_ptr<t_adv_subterranean_gate> new_upper, t_counted_ptr<t_adv_subterranean_gate> new_lower)
			: upper(new_upper), lower(new_lower)
		{
			distance = distance_squared(new_upper->get_position() - new_lower->get_position());
		}

		int                                    distance;
		t_counted_ptr<t_adv_subterranean_gate> upper;
		t_counted_ptr<t_adv_subterranean_gate> lower;
	}; // SIZE(t_gate_pair, 0xc)

	VA(0x0046eaf0, 0xe5)
	bool operator<(t_gate_pair const& left, t_gate_pair const& right)
	{
		if (left.distance < right.distance)
			return true;
		if (left.distance > right.distance)
			return false;

		t_map_point_2d left_position = left.upper->get_position();
		t_map_point_2d right_position = right.upper->get_position();

		if (left_position.row < right_position.row)
			return true;
		if (left_position.row > right_position.row)
			return false;
		if (left_position.column < right_position.column)
			return true;
		if (left_position.column > right_position.column)
			return false;
		left_position = left.lower->get_position();
		right_position = right.lower->get_position();
		if (left_position.row < right_position.row)
			return true;
		if (left_position.row > right_position.row)
			return false;
		if (left_position.column < right_position.column)
			return true;
		if (left_position.column > right_position.column)
			return false;
		return false;
	}
}

VA(0x0046ebe0, 0x29b)
void t_adv_subterranean_gate::calculate_pairs(t_adventure_map* map)
{
	std::vector<t_counted_ptr<t_adv_subterranean_gate> > const&          gates = map->get_subterranean_gates();
	std::vector<t_gate_pair>                                             pairs;
	std::vector<t_counted_ptr<t_adv_subterranean_gate> >::const_iterator upper;
	std::vector<t_counted_ptr<t_adv_subterranean_gate> >::const_iterator lower;

	pairs.reserve(square(gates.size() / 2));
	for (upper = gates.begin(); upper != gates.end(); upper++)
	{
		(*upper)->m_exit = NULL;
		if ((*upper)->get_position().level != k_map_level_surface)
			continue;
		for (lower = gates.begin(); lower != gates.end(); lower++)
		{
			if ((*lower)->get_position().level != k_map_level_underground)
				continue;
			pairs.push_back(t_gate_pair(*upper, *lower));
		}
	}
	std::sort(pairs.begin(), pairs.end());

	std::vector<t_gate_pair>::iterator pair;

	for (pair = pairs.begin(); pair != pairs.end(); pair++)
	{
		if (pair->upper->m_exit.get() == NULL && pair->lower->m_exit.get() == NULL)
		{
			pair->upper->m_exit = pair->lower;
			pair->lower->m_exit = pair->upper;
		}
	}
}

VA(0x0046eff0, 0x99)
void t_adv_subterranean_gate::destroy()
{
	m_map->remove_subterranean_gate(this);
	t_gateway_base::destroy();
	if (m_exit.get() != NULL)
	{
		assert(m_exit->m_exit.get() == this);
		m_exit->m_exit = NULL;
	}
}

int t_adv_subterranean_gate::get_version() const
{
	return k_version;
}

VA(0x0046f090, 0x29)
void t_adv_subterranean_gate::on_adventure_map_destruction()
{
	m_exit = NULL;
	t_gateway_base::on_adventure_map_destruction();
}

VA(0x0046f0c0, 0x2f)
void t_adv_subterranean_gate::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_gateway_base::place(map, point);
	map.add_subterranean_gate(this);
}

VA(0x0046f0f0, 0x95)
void t_adv_subterranean_gate::pathing_destination_query(t_adventure_path_point const& point,
                                                        t_adventure_path_finder&      finder) const
{
	if (m_exit.get() != NULL)
	{
		t_adv_map_point space;

		if (m_exit->find_adjacent_space(space, *finder.get_army()))
		{
			space.on_bridge = false;
			finder.push(space, point, 0, 0, 0, k_army_path_keep_state);
		}
	}
}

VA(0x0046f190, 0x52)
bool t_adv_subterranean_gate::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	if (!t_gateway_base::read(stream, type, to_gateway_base_save_version(version)))
		return false;
	if (version >= 2)
		m_exit_id = read_adventure_global_id(stream);
	else
		m_exit_id = k_no_global_id;
	return true;
}

VA(0x0046f1f0, 0xa3)
void t_adv_subterranean_gate::read_postplacement(t_adventure_map& map)
{
	if (m_exit_id == k_no_global_id)
		m_exit = NULL;
	else
	{
		t_adventure_object* object = map.get_object_by_global_id(m_exit_id);

		m_exit = dynamic_cast<t_adv_subterranean_gate*>(object);
		assert(m_exit.get() == NULL || m_exit->m_exit_id == get_global_id());
	}
}

VA(0x0046f2a0, 0x43)
bool t_adv_subterranean_gate::write(std::streambuf& stream) const
{
	if (!t_gateway_base::write(stream))
		return false;
	if (m_exit.get() == NULL)
		write_adventure_global_id(stream, k_no_global_id);
	else
		write_adventure_global_id(stream, m_exit->get_global_id());
	return true;
}
