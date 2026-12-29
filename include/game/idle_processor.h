// The base of what does a small piece of work again and again while the game waits for input.
#ifndef IDLE_PROCESSOR_H
#define IDLE_PROCESSOR_H

#include "counted_ptr.h"
#include "game_time.h"

#include <list>

class t_idle_list;

int const k_minimum_idle_delay = 20; // who asks for less gets this; most want to be called as often as that

// All times are in milliseconds.
class t_idle_processor
{
public:
	t_idle_processor(unsigned long suspend_count, unsigned long delay);
	t_idle_processor(t_idle_processor const& other);
	virtual ~t_idle_processor();

	unsigned long get_delay() const
	{
		return m_delay;
	}
	unsigned long get_next_time() const
	{
		return m_next_time;
	}
	bool is_active() const
	{
		return m_suspend_count == 0;
	}
	void resume_idle_processing();
	// Calls the processor that is due next. Returns how long the caller may wait
	// before the next call.
	static unsigned long run();
	void                 set_delay(unsigned long delay)
	{
		set_next_time(m_next_time - m_delay + delay);
		m_delay = delay;
	}
	void set_next_time()
	{
		set_next_time(m_next_time + m_delay);
	}
	void set_next_time(unsigned long time);
	void suspend_idle_processing();

protected:
	void         insert();
	virtual void on_idle() = 0;
	void         remove();

	unsigned long                          m_delay;
	t_counted_ptr<t_idle_list>             m_active_processors; // sorted by their next times
	t_counted_ptr<t_idle_list>             m_running_processors;
	std::list<t_idle_processor*>::iterator m_position; // among the active ones; NULL while it is not one of them
	unsigned long                          m_next_time;
	unsigned long                          m_suspend_count;
}; // SIZE(t_idle_processor, 0x1c)

// One that is called whenever the game is idle.
class t_idle_processor_no_delay : public t_idle_processor
{
public:
	t_idle_processor_no_delay(unsigned long suspend_count);
	t_idle_processor_no_delay(t_idle_processor const& other);
}; // SIZE(t_idle_processor_no_delay, 0x1c)

#endif
