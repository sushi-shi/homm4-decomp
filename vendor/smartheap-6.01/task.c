/* What SmartHeap knows of the program that it runs in: its pools, and the threads that report an error. */
#include "shi.h"

t_task _shi_TaskRecord = { MemDefaultErrorHandler };

/* Dropped here: MemRegisterTask, MemUnregisterTask. */

/* In the library for several processors this may turn that support off; here there is nothing to turn off. */
void __cdecl shi_notSMP(void)
{
}

/* Dropped here: _shi_expungeTaskRec. */

void __fastcall _shi_taskRemovePool(t_pool* pool)
{
	t_pool* previous = 0;
	t_task* task = pool->flags & POOL_SHARED ? TASK : pool->owner.task;
	t_pool* at;

	for (at = task->pools; at; previous = at, at = *NEXT_POOL(at))
		if (at == pool)
		{
			if (previous)
				*NEXT_POOL(previous) = *NEXT_POOL(at);
			else
				task->pools = *NEXT_POOL(at);
			if (pool->flags & POOL_SHARED)
				shi_delNextPool(pool);
			return;
		}
}

/* Dropped here. */

/* The record of the running thread, a new one if `create` says so and a place is left. */
t_thread_context* __fastcall _shi_getCurrentThreadContext(t_task* task, int create)
{
	t_thread_context* context = task->contexts;
	unsigned long count = task->context_count;
	unsigned long thread = _shi_getCurrentThreadID();

	while (count--)
	{
		if (context->thread == thread)
			return context;
		context++;
	}
	if (create && task->context_count < THREADS)
	{
		context->thread = thread;
		context->depth = 0;
		task->context_count++;
		return context;
	}
	return 0;
}

void __fastcall _shi_deleteThreadContext(t_task* task, t_thread_context* context)
{
	*context = task->contexts[--task->context_count];
}
