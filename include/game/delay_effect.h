// An action that waits until an animation has shown its key frame. t_delay_effect is the handler
// that the window of the animation gets; it calls execute.
//
// Evidence: t_delay_effect (0x0066a990) and its call operator (0x0066aa60) show the pointer; the
// constructor of t_delayed_effect (0x00554450) stands in the header and sets no member of its own.
#ifndef DELAY_EFFECT_H
#define DELAY_EFFECT_H

#include "counted_ptr.h"
#include "handler.h"

class t_window;

class t_delayed_effect : public t_handler_base
{
public:
	virtual void execute(t_window* window) = 0;
}; // SIZE(t_delayed_effect, 0xc)

class t_delay_effect : public t_handler_base_1<t_window*>
{
public:
	t_delay_effect(t_delayed_effect* effect);

	virtual void operator()(t_window* window);

protected:
	t_counted_ptr<t_delayed_effect> m_effect;
}; // SIZE(t_delay_effect, 0x10)

#endif
