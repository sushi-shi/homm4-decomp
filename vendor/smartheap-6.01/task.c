/* What SmartHeap knows of the program that it runs in: its pools, and the threads that report an error. */
#include "shi.h"

DATA_AT(0x00a89020)
t_task _shi_TaskRecord = { MemDefaultErrorHandler };

/* Dropped here: MemRegisterTask, MemUnregisterTask. */

/* In the library for several processors this may turn that support off; here there is nothing to turn off. */
VA(0x008dda40, 0x1)
void __cdecl shi_notSMP(void)
{
}

/* Dropped here: _shi_expungeTaskRec. */

VA(0x008dda50, 0x98)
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

/* Dropped here: _shi_isTaskRegistered, a name of ours. */

/* The record of the running thread, a new one if `create` says so and a place is left. */
VA(0x008ddaf0, 0x55)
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

VA(0x008ddb50, 0x1d)
void __fastcall _shi_deleteThreadContext(t_task* task, t_thread_context* context)
{
	*context = task->contexts[--task->context_count];
}
