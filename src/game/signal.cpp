#include "precompiled.h"

#include "signal.h"

#include <windows.h>

#include "va.h"

struct t_signal::t_data
{
	HANDLE m_event;
};

VA(0x008441c0, 0x27)
t_signal::t_signal()
	: m_data(new t_data)
{
	m_data->m_event = CreateEvent(0, FALSE, FALSE, 0);
}

VA(0x008441f0, 0x1b)
t_signal::~t_signal()
{
	CloseHandle(m_data->m_event);
}

VA(0x00844210, 0xc)
void t_signal::set()
{
	SetEvent(m_data->m_event);
}

// Dead in retail (never called).
bool t_signal::wait()
{
	DWORD result = WaitForSingleObject(m_data->m_event, INFINITE);

	return result == WAIT_OBJECT_0;
}

VA(0x00844220, 0x18)
bool t_signal::wait(int milliseconds)
{
	DWORD result = WaitForSingleObject(m_data->m_event, milliseconds);

	return result == WAIT_OBJECT_0;
}

// Dead in retail (never called): false as well if a message of Windows comes first.
//
// Evidence: length and calls are those of the debug build, and in both programs the imports of
// PeekMessage and MsgWaitForMultipleObjects are loaded in front of those of windows_game.cpp, as
// this order of the two gives. Which constant the first return has and that the message stays in
// the queue is a conclusion.
bool t_signal::wait_for_message(int milliseconds)
{
	MSG message;

	if (PeekMessage(&message, 0, 0, 0, PM_NOREMOVE))
		return false;

	DWORD result = MsgWaitForMultipleObjects(1, &m_data->m_event, FALSE, milliseconds, QS_ALLINPUT);

	return result == WAIT_OBJECT_0;
}
