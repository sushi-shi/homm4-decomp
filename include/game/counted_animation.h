// An animation that the battlefield waits for before the next creature acts.
//
// Evidence: the names of the class and of its functions are those of the debug build, m_has_ended
// is ours.
#ifndef COUNTED_ANIMATION_H
#define COUNTED_ANIMATION_H

#include "combat_action_message_displayer.h"

class t_counted_animation : public t_combat_action_message_displayer
{
public:
	t_counted_animation(t_battlefield& battlefield);
	virtual ~t_counted_animation();

	void animation_ended();

protected:
	bool m_has_ended;
}; // SIZE(t_counted_animation, 0x28)

#endif
