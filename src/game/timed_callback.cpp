#include "precompiled.h"
#include "timed_callback.h"

t_timed_callback::t_timed_callback()
	: t_idle_processor(1, k_minimum_idle_delay)
{
}

void t_timed_callback::stop()
{
	if (is_active())
		suspend_idle_processing();
}

void t_timed_callback::start(unsigned long delay, t_handler handler)
{
	set_delay(delay);
	m_handler = handler;
	if (!is_active())
		resume_idle_processing();
}

void t_timed_callback::on_idle()
{
	stop();
	m_handler();
}
