// Calls a handler once, after some time.
#ifndef TIMED_CALLBACK_H
#define TIMED_CALLBACK_H

#include "fixed_ints.h"
#include "handler.h"
#include "idle_processor.h"

class t_timed_callback : private t_idle_processor
{
public:
	t_timed_callback();

	virtual void on_idle();

	void start(u32 delay, t_handler handler);
	void stop();

private:
	t_handler m_handler;
};

#endif
