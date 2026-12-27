#include "precompiled.h"

#include "data_lock.h"

#include "platform/task.h"

struct t_data_lock::t_data
{
	platform::t_task_lock* m_section;
};

t_data_lock::t_data_lock()
	: m_data(new t_data)
{
	m_data->m_section = platform::create_lock();
}

t_data_lock::~t_data_lock()
{
	platform::close_lock(m_data->m_section);
}

void t_data_lock::lock()
{
	platform::lock(m_data->m_section);
}

void t_data_lock::unlock()
{
	platform::unlock(m_data->m_section);
}
