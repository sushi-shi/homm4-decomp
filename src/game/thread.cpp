#include "precompiled.h"

#include "thread.h"

#include "platform/task.h"

struct t_thread::t_data
{
	platform::t_task* m_handle;
	bool              m_stop_requested;
};

unsigned long thread_function(void* argument)
{
	t_thread* thread = static_cast<t_thread*>(argument);

	return thread->run();
}

t_thread::t_thread()
	: m_data(new t_data)
{
	m_data->m_handle = 0;
	m_data->m_stop_requested = false;
}

t_thread::~t_thread()
{
	stop(true);
	if (m_data->m_handle != 0)
		platform::close_task(m_data->m_handle);
}

// Never called: Retail bug: returns whether the exit code could be read, not the code.
unsigned long t_thread::get_exit_code() const
{
	if (m_data->m_handle == 0)
		return 0;
	return 1;
}

// Never called.
bool t_thread::is_running() const
{
	if (m_data->m_handle == 0)
		return false;
	return platform::task_is_running(m_data->m_handle);
}

void t_thread::stop(bool wait)
{
	m_data->m_stop_requested = true;
	if (wait)
		wait_to_end();
}

void t_thread::wait_to_end()
{
	if (m_data->m_handle == 0)
		return;
	platform::wait_for_task(m_data->m_handle);
}

bool t_thread::stop_requested() const
{
	return m_data->m_stop_requested;
}

void t_thread::start()
{
	if (m_data->m_handle == 0)
		m_data->m_handle = platform::start_task(thread_function, this);
}
