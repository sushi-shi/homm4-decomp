#include "precompiled.h"

#include "data_lock.h"

#include <windows.h>

#include "va.h"

struct t_data_lock::t_data
{
	CRITICAL_SECTION m_section;
};

VA(0x00658880, 0x1a)
t_data_lock::t_data_lock()
	: m_data(new t_data)
{
	InitializeCriticalSection(&m_data->m_section);
}

VA(0x006588a0, 0x19)
t_data_lock::~t_data_lock()
{
	DeleteCriticalSection(&m_data->m_section);
}

VA(0x006588c0, 0xa)
void t_data_lock::lock()
{
	EnterCriticalSection(&m_data->m_section);
}

VA(0x006588d0, 0xa)
void t_data_lock::unlock()
{
	LeaveCriticalSection(&m_data->m_section);
}
