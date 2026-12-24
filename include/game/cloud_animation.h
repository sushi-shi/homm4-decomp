// Plays the animation of a cloud on the battlefield and takes the cloud away.
//
// Evidence: partial. In the debug build of 2002 the class stands in fireball.cpp. In Complete the constructor (0x005D3A30)
// and on_idle have their own unit.
#ifndef CLOUD_ANIMATION_H
#define CLOUD_ANIMATION_H

#include "combat_actor.h"
#include "counted_animation.h"
#include "counted_idle_processor.h"
#include "counted_ptr.h"

class t_battlefield;

class t_cloud_animation : public t_counted_idle_processor, public t_counted_animation
{
public:
	t_cloud_animation(t_battlefield& battlefield, t_combat_actor& actor);
	virtual ~t_cloud_animation();

	virtual void on_idle();

protected:
	void end_animation();

	t_combat_actor& m_actor;
};

#endif
