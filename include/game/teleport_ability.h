// A creature disappears at one place of the battlefield and appears at another.
//
// Evidence: the constructor 0x0087e0c0 gives the layout.
#ifndef TELEPORT_ABILITY_H
#define TELEPORT_ABILITY_H

#include "counted_animation.h"
#include "counted_idle_processor.h"
#include "handler.h"
#include "map_point_3d.h"

class t_combat_creature;

class t_teleport_ability : public t_counted_idle_processor, public t_counted_animation
{
public:
	t_teleport_ability(t_combat_creature& creature, t_map_point_3d const& destination, t_handler_1<t_combat_creature&> handler);

	virtual void on_idle();

protected:
	t_combat_creature&              m_creature;
	t_map_point_3d                  m_destination;
	t_handler_1<t_combat_creature&> m_handler; // called when it has arrived
}; // SIZE(t_teleport_ability, 0x64)

#endif
