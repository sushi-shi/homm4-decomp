// Shows an actor that stands for a spell on the battlefield. It does something at the key frame and
// removes the actor at the end.
//
// Evidence: the constructor 0x0085e430 gives the layout, on_idle (0x0085e630)
// the use of the members.
#ifndef SPELL_ACTOR_ANIMATION_H
#define SPELL_ACTOR_ANIMATION_H

#include "combat_spell.h"
#include "counted_animation.h"
#include "counted_idle_processor.h"
#include "counted_ptr.h"
#include "handler.h"

class t_combat_actor;

class t_spell_actor_animation : public t_counted_idle_processor, public t_counted_animation
{
public:
	t_spell_actor_animation(t_battlefield& battlefield, t_combat_actor& actor, t_counted_ptr<t_combat_spell> spell,
	                        t_handler handler = t_handler());

	virtual void on_idle();

protected:
	t_combat_actor&               m_actor;
	t_handler                     m_handler; // called once, at the key frame
	t_counted_ptr<t_combat_spell> m_spell;   // lives as long as the animation
}; // SIZE(t_spell_actor_animation, 0x5c)

#endif
