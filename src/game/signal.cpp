#include "precompiled.h"

#include "signal.h"

#include "platform/task.h"

struct t_signal::t_data
{
	platform::t_task_signal* m_event;
};

t_signal::t_signal()
	: m_data(new t_data)
{
	m_data->m_event = platform::create_signal();
}

t_signal::~t_signal()
{
	platform::close_signal(m_data->m_event);
}

void t_signal::set()
{
	platform::set_signal(m_data->m_event);
}

// Never called.
bool t_signal::wait()
{
	return platform::wait_for_signal(m_data->m_event, platform::k_wait_forever);
}

bool t_signal::wait(int milliseconds)
{
	return platform::wait_for_signal(m_data->m_event, milliseconds);
}
