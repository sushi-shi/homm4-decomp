// Plays the pictures of one action of a creature.
//
// Evidence: partial. The constructor 0x007DCC40, set_reverse (0x007DCF20) and the inline functions 0x005F47F0, 0x00568BC0 and
// 0x00568C40.
#ifndef PLAY_COMBAT_ANIMATION_H
#define PLAY_COMBAT_ANIMATION_H

#include "combat_actor_action.h"
#include "counted_animation.h"
#include "counted_idle_processor.h"
#include "counted_ptr.h"
#include "direction.h"
#include "handler.h"

class t_combat_creature;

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

protected:
	virtual void on_idle();

	t_combat_actor_action_id         m_action;
	t_counted_ptr<t_combat_creature> m_creature;
	t_handler_1<t_combat_creature&>  m_end_handler;
	t_handler_1<t_combat_creature&>  m_key_frame_handler;
	bool                             m_unknown_60;
	bool                             m_is_reversed;
	bool                             m_unknown_62; // the creature was dying already
};

#endif
