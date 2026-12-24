#include "precompiled.h"
#include "timed_callback.h"

#include "va.h"

VA(0x0088c4f0, 0x1d)
t_timed_callback::t_timed_callback()
	: t_idle_processor(1, 20)
{
}

VA(0x0088c530, 0xd)
void t_timed_callback::stop()
{
	if (is_active())
		suspend_idle_processing();
}

VA(0x0088c540, 0x9a)
void t_timed_callback::start(unsigned long delay, t_handler handler)
{
	set_delay(delay);
	m_handler = handler;
	if (!is_active())
		resume_idle_processing();
}

VA(0x0088c5e0, 0x21)
void t_timed_callback::on_idle()
{
	if (is_active())
		suspend_idle_processing();
	m_handler();
}
