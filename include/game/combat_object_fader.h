// Shows or hides an object of a combat by steps.
#ifndef COMBAT_OBJECT_FADER_H
#define COMBAT_OBJECT_FADER_H

#include "counted_animation.h"
#include "counted_idle_processor.h"
#include "counted_ptr.h"
#include "handler.h"

class t_abstract_combat_object;
class t_battlefield;

class t_combat_object_fader : public t_counted_idle_processor, public t_counted_animation
{
public:
	t_combat_object_fader(t_battlefield& battlefield, t_abstract_combat_object* object, bool is_fading_in);

	void set_end_handler(t_handler handler)
	{
		m_end_handler = handler;
	}

	virtual void on_idle();

protected:
	t_counted_ptr<t_abstract_combat_object> m_object;
	bool                                    m_is_fading_in;
	t_handler                               m_end_handler;
}; // SIZE(t_combat_object_fader, 0x5c)

#endif
