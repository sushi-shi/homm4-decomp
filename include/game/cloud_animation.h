// Shows a cloud on the battlefield: it appears, stays for one round of its pictures and goes. The
// puff of a boulder has one row of pictures only.
//
// Evidence: 0x005d3a30 to 0x005d4230.
#ifndef CLOUD_ANIMATION_H
#define CLOUD_ANIMATION_H

#include "cached_ptr.h"
#include "counted_animation.h"
#include "counted_idle_processor.h"
#include "map_point_2d.h"

class t_battlefield;
class t_combat_actor;
class t_combat_actor_model;
class t_combat_creature;

class t_cloud_animation : public t_counted_idle_processor, public t_counted_animation
{
public:
	t_cloud_animation(t_battlefield& battlefield, t_combat_actor& actor);

	virtual void on_idle();

protected:
	void         end_animation();

	t_combat_actor& m_actor;
}; // SIZE(t_cloud_animation, 0x54)

// The position is the center of the cloud. Returns 0 if the cloud does not fit on the battlefield.
t_cloud_animation* start_cloud_animation(t_combat_creature* creature, t_battlefield& battlefield,
                                         t_cached_ptr<t_combat_actor_model> model, t_map_point_2d position);
void               start_boulder_animation(t_combat_creature* creature, t_battlefield& battlefield, t_map_point_2d position);

#endif
