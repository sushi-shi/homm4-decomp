#include "precompiled.h"

#include "signal.h"

#include <windows.h>

struct t_signal::t_data
{
	HANDLE m_event;
};

t_signal::t_signal()
	: m_data(new t_data)
{
	m_data->m_event = CreateEvent(NULL, FALSE, FALSE, NULL);
}

t_signal::~t_signal()
{
	CloseHandle(m_data->m_event);
}

void t_signal::set()
{
	SetEvent(m_data->m_event);
}

// Never called.
bool t_signal::wait()
{
	DWORD result = WaitForSingleObject(m_data->m_event, INFINITE);

	return result == WAIT_OBJECT_0;
}

bool t_signal::wait(int milliseconds)
{
	DWORD result = WaitForSingleObject(m_data->m_event, milliseconds);

	return result == WAIT_OBJECT_0;
}

// Never called: false as well if a message of Windows comes first.
bool t_signal::wait_for_message(int milliseconds)
{
	MSG message;

	if (PeekMessage(&message, NULL, 0, 0, PM_NOREMOVE))
		return false;

	DWORD result = MsgWaitForMultipleObjects(1, &m_data->m_event, FALSE, milliseconds, QS_ALLEVENTS);

	return result == WAIT_OBJECT_0;
}
