// Lets a creature go on when the gate of the castle has opened.
#include "precompiled.h"

#include "open_gate_animation.h"

#include "battlefield.h"
#include "combat_creature.h"
#include "va.h"

VA(0x007c8c20, 0x12d)
t_open_gate_animation::t_open_gate_animation(t_combat_creature& creature, t_combat_path& path, t_map_point_2d const& destination,
                                             t_handler_1<t_combat_creature&> handler)
	: t_counted_animation(creature.get_battlefield()), m_creature(creature), m_path(path), m_destination(destination),
	  m_handler(handler)
{
}

VA(0x007c8e10, 0x3b)
void t_open_gate_animation::operator()()
{
	m_battlefield.begin_move(m_creature, m_path, m_destination, m_handler, get_action_message());
	animation_ended();
}
