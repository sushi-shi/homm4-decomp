// A creature in panic runs away from its attacker.
#include "precompiled.h"

#include <vector>

#include "angle.h"
#include "attack.h"
#include "battlefield.h"
#include "can_cast.h"
#include "combat_action_message.h"
#include "combat_creature.h"
#include "combat_path_finder.h"
#include "external_string.h"
#include "handler.h"
#include "replace_keywords.h"
#include "spell_properties.h"

namespace
{
	// Makes the creature run when the animation of the spell is over.
	class t_panic_move : public t_handler_base_1<t_window*>
	{
	public:
		t_panic_move(t_combat_creature* creature, t_combat_path const& path, t_combat_action_message const& message);

		virtual void operator()(t_window* window);

	private:
		t_counted_ptr<t_combat_creature> m_creature;
		t_combat_action_message          m_message;
		t_combat_path                    m_path;
	}; // SIZE(t_panic_move, 0x38)
}

VA(0x007d7f70, 0x215)
t_panic_move::t_panic_move(t_combat_creature* creature, t_combat_path const& path, t_combat_action_message const& message)
{
	m_creature = creature;
	m_message = message;
	m_path = path;
}

VA(0x007d8270, 0x127)
void t_panic_move::operator()(t_window* window)
{
	t_battlefield&                  battlefield = m_creature->get_battlefield();
	t_handler_1<t_combat_creature&> handler;
	t_map_point_2d                  destination = m_path.front();

	handler = bound_handler(battlefield, &t_battlefield::end_walk);
	battlefield.begin_move(*m_creature, m_path, destination, handler, m_message);
}

// The cell that lies away from the attacker and costs the most to reach, but no more than six
// straight steps, for every creature. One of several is drawn.
static bool find_panic_destination(t_battlefield& battlefield, t_combat_creature const& attacker, t_combat_creature const& creature,
                                   t_combat_path_finder& path_finder, int angle, t_map_point_2d const& position,
                                   t_map_point_2d& destination)
{
	t_map_point_2d              point;
	t_map_point_2d              best_point; // Dead in retail (never used): the debug build has it
	std::vector<t_map_point_2d> points;
	int                         best_cost;

	for (point.row = path_finder.get_size(); point.row-- != 0;)
	{
		int end;

		point.column = path_finder.get_row_start(point.row);
		end = path_finder.get_row_end(point.row);

		t_combat_path_data const* data = &path_finder.get_data(point);

		for (; point.column < end; point.column++, data++)
		{
			if (!data->is_reached)
				continue;
			if (data->blocked_cost > 0)
				continue;
			if (data->cost > 6 * k_step_cost)
				continue;

			int point_angle = get_angle(position, point);
			int difference = get_difference(point_angle, angle);

			if (difference > 20)
				continue;

			int cost = data->cost;
			int count = points.size();

			if (count != 0)
			{
				if (cost < best_cost)
					continue;
				if (cost > best_cost)
					points.clear();
			}
			best_cost = cost;
			points.push_back(point);
		}
	}

	if (points.empty())
		return false;

	int index = battlefield.get_random()(points.size(), creature.get_battlefield_id(), attacker.get_battlefield_id(),
	                                     k_combat_random_panic);

	destination = points[index];
	return true;
}

VA(0x007d83a0, 0x57b)
bool t_combat_creature::begin_panic(t_combat_creature const& attacker)
{
	if (!can_affect(attacker, k_spell_panic, *this))
		return false;
	if (get_number() == 0)
		return false;
	if (is_active(k_spell_binding) || is_active(k_spell_frozen))
		return false;

	t_combat_path_finder path_finder(*this, false);
	t_map_point_2d       destination;
	int                  angle = get_angle(attacker.get_footprint_center(), get_footprint_center());

	if (find_panic_destination(get_battlefield(), attacker, *this, path_finder, angle, get_cell_position(), destination) == false)
		return false;

	t_combat_path path;

	if (path_finder.get_path(destination, path) == false)
		return false;

	t_handler_1<t_window*>  handler;
	t_combat_action_message message(attacker, replace_keywords(k_combat_action_cause_effect, "%spell", get_short_spell_name(k_spell_panic)),
	                                k_combat_action_message_priority_normal);

	handler = new t_panic_move(this, path, message);
	m_battlefield.start_animation(*this, k_spell_panic, handler, message);
	return true;
}
