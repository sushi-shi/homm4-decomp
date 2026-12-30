#include "precompiled.h"

#include "thread.h"

#include <windows.h>

struct t_thread::t_data
{
	HANDLE m_handle;
	bool   m_stop_requested;
};

DWORD WINAPI thread_function(void* argument)
{
	t_thread* thread = static_cast<t_thread*>(argument);

	return thread->run();
}

t_thread::t_thread()
	: m_data(new t_data)
{
	m_data->m_handle = NULL;
	m_data->m_stop_requested = false;
}

t_thread::~t_thread()
{
	stop(true);
	if (m_data->m_handle != NULL)
		CloseHandle(m_data->m_handle);
}

// Never called.
//
// Retail bug: returns whether the exit code could be read, not the code.
unsigned long t_thread::get_exit_code() const
{
	unsigned long exit_code;

	if (m_data->m_handle == NULL)
		return 0;
	return GetExitCodeThread(m_data->m_handle, &exit_code);
}

// Never called.
bool t_thread::is_running() const
{
	if (m_data->m_handle == NULL)
		return false;
	return WaitForSingleObject(m_data->m_handle, 0) != WAIT_OBJECT_0;
}

void t_thread::stop(bool wait)
{
	m_data->m_stop_requested = true;
	if (wait)
		wait_to_end();
}

void t_thread::wait_to_end()
{
	if (m_data->m_handle == NULL)
		return;
	WaitForSingleObject(m_data->m_handle, INFINITE);
}

bool t_thread::stop_requested() const
{
	return m_data->m_stop_requested;
}

void t_thread::start()
{
	unsigned long thread_id;

	if (m_data->m_handle == NULL)
		m_data->m_handle = CreateThread(NULL, 0, thread_function, this, 0, &thread_id);
}
