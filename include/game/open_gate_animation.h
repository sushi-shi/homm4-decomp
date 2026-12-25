// Lets a creature go on when the gate of the castle has opened.
//
// Evidence: 0x007c8c20 and 0x007c8e10.
#ifndef OPEN_GATE_ANIMATION_H
#define OPEN_GATE_ANIMATION_H

#include "combat_path_finder_base.h"
#include "counted_animation.h"
#include "handler.h"
#include "map_point_2d.h"

class t_combat_creature;

class t_open_gate_animation : public t_handler_base, public t_counted_animation
{
public:
	t_open_gate_animation(t_combat_creature& creature, t_combat_path& path, t_map_point_2d const& destination,
	                      t_handler_1<t_combat_creature&> handler);

	virtual void operator()();

protected:
	t_combat_creature&              m_creature;
	t_combat_path                   m_path;
	t_map_point_2d                  m_destination;
	t_handler_1<t_combat_creature&> m_handler;
}; // SIZE(t_open_gate_animation, 0x54)

#endif
