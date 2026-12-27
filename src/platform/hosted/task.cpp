// platform/task.h on the host's tasks, which take turns (host.h).
#include "platform/task.h"

#include "host.h"

struct platform::t_task
{
	host::t_task_id id;
};

struct platform::t_task_signal
{
	bool is_set;
};

struct platform::t_task_lock
{
	// 0 while nobody has it.
	host::t_task_id owner;
	i32             count;
};

platform::t_task* platform::start_task(uint32_t (*run)(void* argument), void* argument)
{
	return new t_task { host::start_task([run, argument] { run(argument); }) };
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
