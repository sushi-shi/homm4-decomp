// platform/task.h on the host's tasks, which take turns (host.h).
#include "platform/task.h"

#include "host.h"

struct platform::t_task
{
	host::t_task_id id;
	unsigned long   result;
};

struct platform::t_task_signal
{
	bool is_set;
};

struct platform::t_task_lock
{
	// 0 while nobody has it.
	host::t_task_id owner;
	int             count;
};

platform::t_task* platform::start_task(unsigned long (*run)(void* argument), void* argument)
{
	t_task* task = new t_task { 0, 0 };

	task->id = host::start_task([task, run, argument] { task->result = run(argument); });
	return task;
}

bool platform::task_is_running(t_task* task)
{
	return !host::task_finished(task->id);
}

void platform::wait_for_task(t_task* task)
{
	host::wait_until([task] { return host::task_finished(task->id); });
}

void platform::close_task(t_task* task)
{
	delete task;
}

platform::t_task_signal* platform::create_signal()
{
	return new t_task_signal { false };
}

void platform::set_signal(t_task_signal* signal)
{
	signal->is_set = true;
}

bool platform::wait_for_signal(t_task_signal* signal, uint32_t milliseconds)
{
	bool const is_set = host::wait_until([signal] { return signal->is_set; },
	                                     milliseconds == k_wait_forever ? std::nullopt : std::optional(milliseconds));

	signal->is_set = false;
	return is_set;
}

void platform::close_signal(t_task_signal* signal)
{
	delete signal;
}

platform::t_task_lock* platform::create_lock()
{
	return new t_task_lock { 0, 0 };
}

void platform::lock(t_task_lock* lock)
{
	host::t_task_id const self = host::current_task();

	if (lock->owner != self)
	{
		host::wait_until([lock] { return lock->owner == 0; });
		lock->owner = self;
	}
	++lock->count;
}

void platform::unlock(t_task_lock* lock)
{
	if (--lock->count == 0)
		lock->owner = 0;
}

void platform::close_lock(t_task_lock* lock)
{
	delete lock;
}
