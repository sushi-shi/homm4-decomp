// Calls a handler once, after some time.
//
// Evidence: partial. t_battlefield starts and stops two of them; the constructor 0x0088C4F0 shows the layout. The names of the
// functions are guesses.
#ifndef TIMED_CALLBACK_H
#define TIMED_CALLBACK_H

#include "handler.h"
#include "idle_processor.h"

class t_timed_callback : public t_idle_processor
{
public:
	t_timed_callback();
	virtual ~t_timed_callback()
	{
	}

	virtual void on_idle();

	void start(unsigned long delay, t_handler handler);
	void stop();

private:
	t_handler m_handler;
};

#endif
