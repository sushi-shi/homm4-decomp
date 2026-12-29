#include "precompiled.h"

#include "idle_processor.h"

#include "counted_object.h"

#include <algorithm>
#include <assert.h>

class t_idle_list : public std::list<t_idle_processor*>, public t_counted_object
{
}; // SIZE(t_idle_list, 0x14)

namespace
{

unsigned long const k_minimum_delay = 20;
unsigned long const k_wait_without_processors = 10;

VA(0x00748740, 0xb7)
t_counted_ptr<t_idle_list> get_active_idle_processor_ptrs()
{
	DATA_AT(0x00abdc98)
	static t_counted_ptr<t_idle_list> s_active_processors = new t_idle_list;

	return s_active_processors;
}

VA(0x007488a0, 0xb7)
t_counted_ptr<t_idle_list> get_running_processors()
{
	DATA_AT(0x00abdc90)
	static t_counted_ptr<t_idle_list> s_running_processors = new t_idle_list;

	return s_running_processors;
}

}

VA(0x00748970, 0x190)
unsigned long t_idle_processor::run()
{
	t_idle_list& active_processors = *get_active_idle_processor_ptrs();

	if (active_processors.empty())
		return k_wait_without_processors;

	unsigned long     time = get_time();
	t_idle_processor* processor = active_processors.front();
	long              delay = elapsed_time(processor->get_next_time(), time);

	if (delay > 0)
	{
		// The timer of Windows comes late.
		delay -= 5;
		if (delay < 0)
			delay = 0;
		return delay;
	}

	t_idle_list& running_processors = *get_running_processors();

	std::list<t_idle_processor*>::iterator position;

	running_processors.push_back(processor);
	processor->set_next_time();
	processor->on_idle();
	position = std::find(running_processors.begin(), running_processors.end(), processor);
	if (position != running_processors.end())
	{
		time = get_time();
		if (processor->get_next_time() < time)
			processor->set_next_time(time);
		running_processors.erase(position);
	}
	return 0;
}

VA(0x00748b00, 0x12d)
t_idle_processor::t_idle_processor(unsigned long suspend_count, unsigned long delay)
	: m_suspend_count(suspend_count)
{
	m_active_processors = get_active_idle_processor_ptrs();
	m_running_processors = get_running_processors();
	m_position = NULL;
	m_delay = delay;
	if (m_delay < k_minimum_delay)
		m_delay = k_minimum_delay;
	m_next_time = get_time() + m_delay;
	insert();
}

// Dead in retail (never called): it forgets m_running_processors, which the
// destructor uses.
t_idle_processor::t_idle_processor(t_idle_processor const& other)
	: m_suspend_count(other.m_suspend_count)
{
	m_active_processors = get_active_idle_processor_ptrs();
	m_position = NULL;
	m_delay = other.m_delay;
	m_next_time = get_time() + m_delay;
	insert();
}

VA(0x00748c50, 0x114)
t_idle_processor::~t_idle_processor()
{
	remove();
	m_running_processors->remove(this);
}

VA(0x00748d70, 0x9a)
void t_idle_processor::insert()
{
	t_idle_list& active_processors = *m_active_processors;

	if (m_position != NULL)
		return;
	if (m_suspend_count > 0)
		return;
	m_position = active_processors.end();
	while (m_position != active_processors.begin())
	{
		m_position--;
		if (elapsed_time((*m_position)->get_next_time(), m_next_time) <= 0)
		{
			m_position++;
			break;
		}
	}
	m_position = active_processors.insert(m_position, this);
}

VA(0x00748e10, 0x3a)
void t_idle_processor::remove()
{
	if (m_position == NULL)
		return;

	t_idle_list& active_processors = *m_active_processors;

	active_processors.erase(m_position);
	m_position = NULL;
}

VA(0x00748e50, 0x4a)
void t_idle_processor::set_next_time(unsigned long time)
{
	remove();
	m_next_time = time;
	insert();
}

VA(0x00748ea0, 0x22)
void t_idle_processor::resume_idle_processing()
{
	assert(m_suspend_count > 0);
	m_suspend_count--;
	if (m_suspend_count == 0)
	{
		m_next_time = get_time() + m_delay;
		insert();
	}
}

VA(0x00748ed0, 0x47)
void t_idle_processor::suspend_idle_processing()
{
	if (m_suspend_count++ == 0)
		remove();
}

VA(0x00748f20, 0x5f)
t_idle_processor_no_delay::t_idle_processor_no_delay(unsigned long suspend_count)
	: t_idle_processor(suspend_count, 0)
{
	m_delay = 0;
	m_next_time = get_time() + m_delay;
}

// Dead in retail (never called): makes one from any other processor.
t_idle_processor_no_delay::t_idle_processor_no_delay(t_idle_processor const& other)
	: t_idle_processor(other)
{
}
