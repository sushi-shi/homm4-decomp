// An action that waits until an animation has shown its key frame. t_delay_effect is the handler
// that the window of the animation gets; it calls execute.
#ifndef DELAY_EFFECT_H
#define DELAY_EFFECT_H

#include "counted_ptr.h"
#include "handler.h"

class t_window;

class t_delayed_effect : public t_handler_base
{
public:
	virtual void execute(t_window* window) = 0;
};

class t_delay_effect : public t_handler_base_1<t_window*>
{
public:
	t_delay_effect(t_delayed_effect* effect);

	virtual void operator()(t_window* window);

protected:
	t_counted_ptr<t_delayed_effect> m_effect;
};

#endif
