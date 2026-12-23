#include "precompiled.h"

#include "thread.h"

#include <windows.h>

#include "va.h"

struct t_thread::t_data
{
	HANDLE m_handle;
	bool   m_stop_requested;
};

VA(0x0088ad80, 0xc)
unsigned long __stdcall thread_function(void* argument)
{
	t_thread* thread = static_cast<t_thread*>(argument);

	return thread->run();
}

VA(0x0088ad90, 0x2a)
t_thread::t_thread()
	: m_data(new t_data)
{
	m_data->m_handle = 0;
	m_data->m_stop_requested = false;
}

VA(0x0088ade0, 0x40)
t_thread::~t_thread()
{
	stop(true);
	if (m_data->m_handle != 0)
		CloseHandle(m_data->m_handle);
}

// Dead in retail (never called): Retail bug: returns whether the exit code could be read, not the code.
unsigned long t_thread::get_exit_code() const
{
	unsigned long exit_code;

	if (m_data->m_handle == 0)
		return 0;
	return GetExitCodeThread(m_data->m_handle, &exit_code);
}

// Dead in retail (never called):
bool t_thread::is_running() const
{
	if (m_data->m_handle == 0)
		return false;
	return WaitForSingleObject(m_data->m_handle, 0) != WAIT_OBJECT_0;
}

VA(0x0088ae20, 0x24)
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
	WaitForSingleObject(m_data->m_handle, INFINITE);
}

VA(0x0088ae50, 0x7)
bool t_thread::stop_requested() const
{
	return m_data->m_stop_requested;
}

VA(0x0088ae60, 0x26)
void t_thread::start()
{
	unsigned long thread_id;

	if (m_data->m_handle == 0)
		m_data->m_handle = CreateThread(0, 0, thread_function, this, 0, &thread_id);
}
