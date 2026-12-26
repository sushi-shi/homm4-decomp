// Plays the pictures of one action of a creature.
//
// Evidence: 0x007dcc40 to 0x007dcf60 and the inline functions 0x005f47f0, 0x00568bc0 and
// 0x00568c40.
#ifndef PLAY_COMBAT_ANIMATION_H
#define PLAY_COMBAT_ANIMATION_H

#include "combat_actor_action.h"
#include "combat_creature.h"
#include "counted_animation.h"
#include "counted_idle_processor.h"
#include "counted_ptr.h"
#include "direction.h"
#include "handler.h"


class t_play_combat_animation : public t_counted_idle_processor, public t_counted_animation
{
public:
	t_play_combat_animation(t_combat_creature& creature, t_direction direction, t_combat_actor_action_id action, bool play_sound);
	virtual ~t_play_combat_animation();

	t_combat_actor_action_id get_action() const
	{
		return m_action;
	}
	t_handler_1<t_combat_creature&> get_end_handler() const
	{
		return m_end_handler;
	}
	void set_end_handler(t_handler_1<t_combat_creature&> handler)
	{
		m_end_handler = handler;
	}
	void set_key_frame_handler(t_handler_1<t_combat_creature&> handler)
	{
		m_key_frame_handler = handler;
	}
	void set_reverse(bool reverse);

	virtual void on_idle();

protected:
	t_combat_actor_action_id         m_action;
	t_counted_ptr<t_combat_creature> m_creature;
	t_handler_1<t_combat_creature&>  m_end_handler;
	t_handler_1<t_combat_creature&>  m_key_frame_handler;
	bool                             m_has_shown_key_frame;
	bool                             m_is_reversed;
	bool                             m_has_begun; // the creature shows the first pictures of the action
}; // SIZE(t_play_combat_animation, 0x64)

#endif
