// The game's threads and what they share: t_thread, t_signal and t_data_lock are built on these.
//
//     t_sound_thread       refills the buffers of the sounds that play, four times a second
//     t_sequence_loader    loads the animations of a fight before they are needed
//
// On the port a thread is a task: one task runs at a time, and the others get their turn when it waits, sleeps or
// looks for an event of the window, in the order they were started (docs/porting.md). So a lock only remembers
// who has it, and a signal or a task is waited for by letting the others run.
#ifndef PLATFORM_TASK_H
#define PLATFORM_TASK_H

#include <stdint.h>

namespace platform
{
	struct t_task;
	struct t_task_signal;
	struct t_task_lock;

	uint32_t const k_wait_forever = 0xffffffff;

	// CreateThread: the task first runs when the caller waits.
	t_task* start_task(unsigned long (*run)(void* argument), void* argument);
	bool    task_is_running(t_task* task);
	void    wait_for_task(t_task* task);
	// What run returned, 0 while it runs.
	unsigned long task_result(t_task* task);
	// The task must have ended.
	void close_task(t_task* task);

	// An event of Windows that resets itself: one waiter goes on for each set.
	t_task_signal* create_signal();
	void           set_signal(t_task_signal* signal);
	// False when the time ran out first.
	bool wait_for_signal(t_task_signal* signal, uint32_t milliseconds);
	void close_signal(t_task_signal* signal);

	// A critical section of Windows: the task that has it may take it again.
	t_task_lock* create_lock();
	void         lock(t_task_lock* lock);
	void         unlock(t_task_lock* lock);
	void         close_lock(t_task_lock* lock);
}

#endif
