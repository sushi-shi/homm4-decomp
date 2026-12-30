// The base of what does a small piece of work again and again while the game waits for input.
#ifndef IDLE_PROCESSOR_H
#define IDLE_PROCESSOR_H

#include "fixed_ints.h"
#include "counted_ptr.h"
#include "game_time.h"

#include <list>

class t_idle_list;

i32 const k_minimum_idle_delay = 20; // who asks for less gets this; most want to be called as often as that

// All times are in milliseconds.
class t_idle_processor
{
public:
	t_idle_processor(u32 suspend_count, u32 delay);
	t_idle_processor(t_idle_processor const& other);
	virtual ~t_idle_processor();

	u32 get_delay() const
	{
		return m_delay;
	}
	u32 get_next_time() const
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
	static u32 run();
	void                 set_delay(u32 delay)
	{
		set_next_time(m_next_time - m_delay + delay);
		m_delay = delay;
	}
	void set_next_time()
	{
		set_next_time(m_next_time + m_delay);
	}
	void set_next_time(u32 time);
	void suspend_idle_processing();

protected:
	void         insert();
	virtual void on_idle() = 0;
	void         remove();

	u32                          m_delay;
	t_counted_ptr<t_idle_list>             m_active_processors; // sorted by their next times
	t_counted_ptr<t_idle_list>             m_running_processors;
	std::list<t_idle_processor*>::iterator m_position; // among the active ones; iterator() while it is not one of them
	u32                          m_next_time;
	u32                          m_suspend_count;
};

// One that is called whenever the game is idle.
class t_idle_processor_no_delay : public t_idle_processor
{
public:
	t_idle_processor_no_delay(u32 suspend_count);
	t_idle_processor_no_delay(t_idle_processor const& other);
};

#endif
