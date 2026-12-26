/* What happens when something goes wrong: the handler of the program is called, or ours. */
#include "shi.h"

#pragma pack(push, 2)
typedef struct t_message
{
	long code;
	char text[22];
} t_message;
#pragma pack(pop)

DATA_AT(0x00a89100)
t_message _shi_errorMessages[] =
{
	{ 0, "" },
	{ 1, "MEM_INTERNAL_ERROR" },
	{ 2, "" },
	{ 3, "MEM_BLOCK_TOO_BIG" },
	{ 4, "MEM_ALLOC_ZERO" },
	{ 5, "MEM_RESIZE_FAILED" },
	{ 6, "MEM_LOCK_ERROR" },
	{ 7, "MEM_EXCEEDED_CEILING" },
	{ 8, "MEM_TOO_MANY_PAGES" },
	{ 9, "MEM_TOO_MANY_TASKS" },
	{ 10, "MEM_BAD_MEM_POOL" },
	{ 11, "MEM_BAD_BLOCK" },
	{ 12, "MEM_BAD_FREE_BLOCK" },
	{ 13, "MEM_BAD_HANDLE" },
	{ 14, "MEM_BAD_POINTER" },
	{ 15, "MEM_WRONG_TASK" },
	{ 16, "MEM_NOT_FIXED_SIZE" },
	{ 17, "MEM_BAD_FLAGS" },
	{ 18, "MEM_UNSUPPORTED" },
};

/* Calls the handler with no lock held, so that it may use the pool, and takes the locks again. Whether another try is worth it. */
VA(0x008ddb70, 0x2c8)
int __fastcall _shi_invokeErrorHandler1(t_pool* pool, int code)
{
	int result;
	int (__stdcall* callback)(t_error* error);
	t_error err;
	int count;
	int pool_lock_count;
	/* Chosen for the match, not proven: nothing reads the 0. With it the two lock counts are read back in the program's order. */
	int mov_lock_count = 0;

	err.pool = pool;
	err.code = code;
	if (!TASK)
		return 0;
	if (!LOCK_GLOBAL())
		return 0;
	if (TASK->handler)
	{
		if (_shi_sysValidateFunction(TASK->handler))
			callback = TASK->handler;
		else
			callback = TASK->handler = MemDefaultErrorHandler;
	}
	else
		callback = 0;
	UNLOCK_GLOBAL();
	if (!callback)
		return 0;

	pool_lock_count = 0;
	if (pool && _shi_sysValidatePtr(pool, sizeof(t_pool), 0x102) && pool->magic == POOL_MAGIC && pool->flags & POOL_LOCKED)
	{
		LOCK_POOL(pool, 0);
		pool_lock_count = pool->lock_count;
	}
	LOCK_MOVEABLE(0);
	mov_lock_count = _shi_mutexMovLockCount;
	for (count = mov_lock_count; count > 0; count--)
	{
		UNLOCK_MOVEABLE();
	}
	mov_lock_count--;
	for (count = pool_lock_count; count > 0; count--)
	{
		UNLOCK_POOL(pool);
	}
	if (pool_lock_count)
		pool_lock_count--;

	__try
	{
		if (_shi_detectErrorRecursion(TASK, &err, 0))
			result = 0;
		else
			result = callback(&err);
	}
	__finally
	{
		MemErrorUnwind();
	}

	while (pool_lock_count-- && shi_enterPoolMutexSafely(pool))
		;
	while (mov_lock_count--)
	{
		LOCK_MOVEABLE(0);
	}
	return result;
}

VA(0x008dde40, 0x79)
int __stdcall MemDefaultErrorHandler(t_error* error)
{
	t_task* task = TASK;
	int code = error->code;
	int can_retry;
	char const* text;

	if (!task)
		return 0;
	switch (code)
	{
	case ERROR_OUT_OF_MEMORY:
		can_retry = 1;
		break;
	case ERROR_BLOCK_TOO_BIG:
	case ERROR_ALLOC_ZERO:
	case ERROR_RESIZE_FAILED:
	case ERROR_LOCK:
	case ERROR_EXCEEDED_CEILING:
	case ERROR_TOO_MANY_PAGES:
	case ERROR_TOO_MANY_TASKS:
	case ERROR_BAD_POOL:
	case ERROR_BAD_BLOCK:
	case ERROR_BAD_FREE_BLOCK:
	case ERROR_BAD_HANDLE:
	case ERROR_BAD_POINTER:
		can_retry = 0;
		break;
	case ERROR_NOT_FIXED_SIZE:
	case ERROR_BAD_FLAGS:
	case ERROR_UNSUPPORTED:
		can_retry = 0;
		break;
	default:
		can_retry = 0;
		code = ERROR_INTERNAL;
		break;
	}
	text = _shi_getString(code);
	return _shi_sysReportError(text, can_retry, task, error);
}

VA(0x008ddec0, 0x19)
char const* __fastcall _shi_getString(int code)
{
	DATA_AT(0x00999630)
	static char const szOutMem[] = "Out of memory.  Please free some memory, then choose retry.";

	return code == ERROR_OUT_OF_MEMORY ? szOutMem : _shi_errorMessages[code].text;
}

/* Dropped here: MemSetErrorHandler. */

/* Whether this thread is in the handler already, but for one error in memory that may come from within another's report. */
VA(0x008ddee0, 0xa1)
int __fastcall _shi_detectErrorRecursion(t_task* task, t_error* error, int depth)
{
	t_thread_context* context;
	int before;

	if (error && error->code == ERROR_OUT_OF_MEMORY)
		depth++;
	if (!LOCK_GLOBAL())
		return 0;
	context = _shi_getCurrentThreadContext(task, 1);
	if (!context)
	{
		UNLOCK_GLOBAL();
		_shi_sysReportError("\r\nMemory errors in too many threads concurrently.\n\r", 0, task, 0);
		return 1;
	}
	before = context->depth++;
	UNLOCK_GLOBAL();
	if (before == depth + 1)
		_shi_sysReportError("\r\nSmartHeap error handler recursively re-entered.\n\r", 0, task, 0);
	return before > depth;
}

/* A handler that leaves with longjmp calls this first. */
VA(0x008ddf90, 0x50)
void __stdcall MemErrorUnwind(void)
{
	t_task* task = TASK;
	t_thread_context* context;

	if (task && LOCK_GLOBAL())
	{
		context = _shi_getCurrentThreadContext(task, 0);
		if (context && !--context->depth)
			_shi_deleteThreadContext(task, context);
		UNLOCK_GLOBAL();
	}
}
