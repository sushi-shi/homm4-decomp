#include "precompiled.h"

#include "data_lock.h"

#include <windows.h>

struct t_data_lock::t_data
{
	CRITICAL_SECTION m_section;
};

t_data_lock::t_data_lock()
	: m_data(new t_data)
{
	InitializeCriticalSection(&m_data->m_section);
}

t_data_lock::~t_data_lock()
{
	DeleteCriticalSection(&m_data->m_section);
}

void t_data_lock::lock()
{
	EnterCriticalSection(&m_data->m_section);
}

void t_data_lock::unlock()
{
	LeaveCriticalSection(&m_data->m_section);
}
