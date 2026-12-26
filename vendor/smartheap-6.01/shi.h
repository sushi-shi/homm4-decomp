/*
 * What the files of SmartHeap share: the layout of a pool and of its pages, the variables, and the functions that one file has and
 * another calls.
 *
 * The names of the functions are the maker's, as its libraries and DLLs show them, and so are most of the variables' names. The
 * types (but for the tag _SHI_Pool), the fields, the constants and the macros have names of ours.
 *
 * A pool hands out blocks from pages. A page lies in a segment, which begins at a multiple of 64 KB, so the address of a block
 * gives its page:
 *
 *    0x....0000     +0x10             +0x34
 *    | t_segment    | t_page          | blocks ...        end |
 *
 * A pool stands in a segment, too. Every page has a header elsewhere, a t_page_header, and the headers of one kind of page form a
 * ring that the pool points to.
 */
#ifndef SHI_H
#define SHI_H

#include <windows.h>

#include "../../include/game/va.h"

/* Kinds of pages: places in t_pool.pages, and the last three bits of t_page.magic. */
#define PAGE_VARIABLE 0             /* blocks of any size */
#define PAGE_FIXED_SIZE 1           /* blocks of the one size that the pool was given */
#define PAGE_MOVEABLE 2             /* blocks of any size that a handle finds */
#define PAGE_EXTERNAL 3             /* one large block */
#define PAGE_SMALL 4                /* small blocks with their size in front */
#define PAGE_SMALL_SIZE 5           /* small blocks of one size */
#define PAGE_FREE 6
#define PAGE_KINDS 7

#define POOL_MAGIC 0xbead
#define PAGE_MAGIC 0xcad0
#define PAGE_KIND_MASK 7
#define PAGE_MAGIC_MASK 0xfff8

/* t_pool.flags */
#define POOL_SHARED 1               /* by several processes */
#define POOL_LOCKED 2               /* a lock guards it */
#define POOL_VIRTUAL_LOCK 4         /* its memory is never paged out */
#define POOL_ZERO 8
#define POOL_NAMED 0x10
#define POOL_REGION 0x20
#define POOL_SERIALIZED 0x8000      /* asks for POOL_LOCKED */

/* More of what is asked of a new pool or region. */
#define REGION_ZERO 0x100
#define REGION_ONE_PAGE 0x1000      /* no more than fits in one segment */
#define REGION_TOP_DOWN 0x2000
#define REGION_IN_POOL 0x4000

/* What a caller asks of a block. */
#define BLOCK_ZERO 1
#define BLOCK_MOVEABLE 2
#define BLOCK_RESIZEABLE 4
#define BLOCK_IN_PLACE 8            /* a block changes its size where it is, or not at all */
#define BLOCK_NO_GROW 0x10
#define BLOCK_NO_EXTERNAL 0x20
#define BLOCK_NO_COMPACT 0x40

#define SMALL_SIZES 251

/* What a walk finds. */
#define WALK_END 0
#define WALK_OK 1
#define WALK_CORRUPT (-2)
#define FREE_LIST_CORRUPT (-1)

#define SEGMENT_BYTES 0x10000
#define SEGMENT_MASK 0xffff0000
#define SEGMENT_HEADER 0x10
#define SEGMENT_USED 1
#define SEGMENT_ALONE 0x10
#define ROUND_TO_SEGMENT(size) (((size) + (SEGMENT_BYTES - 1)) & SEGMENT_MASK)
#define LARGEST_PAGE (SEGMENT_BYTES - SEGMENT_HEADER)

/* The page of the processor, asked for once. */
#define SYSTEM_PAGE (shi_systemPage ? shi_systemPage : (shi_systemPage = shi_getPageSize()))
#define SMALLEST_PAGE (SYSTEM_PAGE - SEGMENT_HEADER)
#define ROUND_TO_PAGE(size) (((size) + SYSTEM_PAGE - 1) & ~(SYSTEM_PAGE - 1))

#ifdef __cplusplus
extern "C" {
#endif

typedef struct _SHI_Pool t_pool;
typedef struct t_page t_page;
typedef struct t_page_header t_page_header;
typedef struct t_segment t_segment;
typedef struct t_extent t_extent;

/*
 * Memory comes from Windows in regions, a region is cut into segments, and segments that lie side by side are free or in use:
 *
 *    region:  | segment, used | segment, free | segment, used | last segment |
 *                                   ^ t_extent of its own          ^ t_extent of the region
 */
struct t_segment
{
	union
	{
		unsigned long size;         /* in use: its length + SEGMENT_USED */
		t_extent* free;             /* free: its extent */
	} is;
	t_extent* region;               /* of the last segment in a region: the region */
	unsigned long committed;
	unsigned long previous;         /* the length of the segment before it, if that is free. SEGMENT_ALONE: a region of its own */
};

/* A free segment or a region, in a ring that is sorted by address. */
struct t_extent
{
	t_segment* segment;             /* of a region: its last */
	t_extent* next;
	t_extent* previous;
	unsigned long size;
};

struct t_page_header
{
	unsigned short largest;         /* the size of the largest free block in the page */
	unsigned short flags;
	t_page* page;
	t_page_header* next;
	t_page_header* previous;
};

struct t_page
{
	t_pool* pool;
	t_page_header* header;
	unsigned short used;            /* blocks */
	unsigned short magic;           /* PAGE_MAGIC and the kind */
	void* free;
	char* end;
	char* unused;                   /* behind the last block that was ever used */
	t_page* previous;               /* the ring of the pages with small blocks of this size */
	t_page* next;
	unsigned long small_size;       /* in units of four bytes */
};

typedef struct t_error
{
	int code;
	t_pool* pool;
	char unknown_8[0x8c];
} t_error;

typedef struct t_thread_context
{
	unsigned long thread;
	long depth;
} t_thread_context;

#define THREADS 25

typedef struct t_task
{
	int (__stdcall* handler)(t_error* error);
	t_pool* pools;
	unsigned long unknown_8;
	unsigned long unknown_c;
	t_thread_context contexts[THREADS];
	unsigned long context_count;
	unsigned long unknown_dc;
} t_task;

struct _SHI_Pool
{
	t_page_header* pages[PAGE_KINDS];
	t_page_header* free_headers;
	void* unknown_20;
	void* unknown_24;
	unsigned short magic;
	unsigned short flags;
	unsigned short fixed_size;
	unsigned short small_size;      /* the largest small block */
	unsigned short page_size;
	unsigned short quarter_page;
	unsigned long size;
	unsigned long floor;
	unsigned long ceiling;
	unsigned long grow_increment;
	unsigned long free_limit;
	unsigned long free_size;
	unsigned long unknown_4c;
	unsigned long unknown_50;
	void* (__fastcall* allocate_small)(t_pool* pool, unsigned int flags, unsigned long size);
	t_pool* next;                   /* in the list of the task */
	union
	{
		t_task* task;
		char mutex_name[12];        /* of a shared pool */
	} owner;
	char* base;                     /* of the segments: what was reserved, and what of it was committed so far */
	unsigned long reserved;
	unsigned long committed;
	t_extent* unused_extents;
	t_extent* free_segments;
	t_extent free_end;
	t_extent* regions;
	t_extent region_end;
	CRITICAL_SECTION lock;
	unsigned long lock_count;
	unsigned long unknown_bc;
	t_pool* next_to_free;
	void* small_free[SMALL_SIZES];  /* the free blocks of each size, in units of four bytes */
	void* header_blocks;
	t_page_header first_header;
};

/* A moveable block is found through its handle. */
typedef struct t_handle
{
	void* block;
	unsigned short unknown_4;
	unsigned char locks;
	unsigned char unknown_7;
} t_handle;

/*
 * The word in front of a block of any size: its length with this word, a multiple of four, and what the other bits say. A used
 * block that moves has a pointer to its handle in its last bytes.
 */
#define VARIABLE_USED 1
#define VARIABLE_PREVIOUS_USED 2    /* the block before it is in use */
#define VARIABLE_MOVEABLE 0x8000
#define VARIABLE_SIZE(word) ((word) & VARIABLE_USED ? (word) & 0x7ffc : (word) & 0xfffc)

/* A free block of any size. The last of the ring is no block: it stands at the end of the page. */
#pragma pack(push, 2)
typedef struct t_variable
{
	unsigned short word;
	struct t_variable* next;
	struct t_variable* previous;
} t_variable;
#pragma pack(pop)

/* Where the blocks of a page begin. */
#define FIRST_FIXED(page) ((char*)(page) + sizeof(t_page))
#define FIRST_VARIABLE(page) ((char*)(page) + sizeof(t_page) + sizeof(unsigned short))
#define FIRST_SMALL(page) ((char*)(page) + sizeof(t_page) + sizeof(unsigned long))

/* The page of a block, and whether it looks like one. */
#define PAGE_OF(block) ((t_page*)(((unsigned long)(block) & SEGMENT_MASK) + SEGMENT_HEADER))
#define HAS_PAGE_MAGIC(page) (((page)->magic & PAGE_MAGIC_MASK) == PAGE_MAGIC)
#define IS_PAGE(page) (HAS_PAGE_MAGIC(page) && ((page)->magic & PAGE_KIND_MASK) < PAGE_KINDS)

/* How far an address lies behind another in the same segment. */
#define PAGE_OFFSET(address, from) ((unsigned short)((char*)(address) - (char*)(from)))

/* Whether a page is as long as it says: in memory of ours, and inside its segment. */
#define PAGE_FITS(page, length) \
	((length) <= 0xffff && _shi_sysValidatePtr(page, length, 0x1002) && _shi_sysSize(page) - 1 >= (length))

/* What the walk through a pool shows of a block. */
typedef struct t_pool_entry
{
	void* entry;
	t_pool* pool;
	int kind;
	int in_use;
	unsigned long size;
	void* handle;
	unsigned long locks;
	t_page_header* page;
	t_pool* walked;
} t_pool_entry;

/* What a process keeps of a pool that it shares with others, in memory of its own. */
typedef struct t_shared
{
	t_pool* pool;
	t_pool* next_pool;              /* in the list of the task */
	HANDLE mapping;
	HANDLE mutex;
	struct t_shared* next;
	struct t_shared* previous;
} t_shared;

/* Errors, places in the table of their names. */
#define ERROR_INTERNAL 1
#define ERROR_OUT_OF_MEMORY 2
#define ERROR_BLOCK_TOO_BIG 3
#define ERROR_ALLOC_ZERO 4
#define ERROR_RESIZE_FAILED 5
#define ERROR_LOCK 6
#define ERROR_EXCEEDED_CEILING 7
#define ERROR_TOO_MANY_PAGES 8
#define ERROR_TOO_MANY_TASKS 9
#define ERROR_BAD_POOL 10
#define ERROR_BAD_BLOCK 11
#define ERROR_BAD_FREE_BLOCK 12
#define ERROR_BAD_HANDLE 13
#define ERROR_BAD_POINTER 14
#define ERROR_WRONG_TASK 15
#define ERROR_NOT_FIXED_SIZE 16
#define ERROR_BAD_FLAGS 17
#define ERROR_UNSUPPORTED 18

/* shmaljmp */
extern int SmartHeap_malloc;

/* defpool */
extern t_pool* MemDefaultPool;
t_pool* __stdcall MemInitDefaultPool(void);

/* defsizfs, defpagsz, defflags */
extern unsigned short MemDefaultPoolBlockSizeFS;
extern unsigned long MemDefaultPoolPageSize;
extern unsigned long MemDefaultPoolFlags;

/* shnewhnd */
int __cdecl shi_call_new_handler_msc(size_t size, int from_malloc);

/* heap */
unsigned long __stdcall MemPoolShrink(t_pool* pool);
unsigned long __fastcall _shi_shrinkPool(t_pool* pool);
unsigned long __stdcall MemPoolPreAllocate(t_pool* pool, unsigned long size, int kind);
void* __stdcall MemAllocPtr(t_pool* pool, unsigned long size, unsigned int flags);
int __stdcall MemFreePtr(void* block);
void* __stdcall MemReAllocPtr(void* block, unsigned long size, unsigned int flags);
unsigned long __stdcall MemSizePtr(void* block);

/* info */
unsigned long __stdcall MemPoolSize(t_pool* pool);
int __stdcall MemPoolWalk(t_pool* pool, t_pool_entry* entry);
int __fastcall _shi_walkPool(t_pool* pool, t_pool_entry* entry, int check, int from_page);
int __fastcall shi_isBlockInUseSmall(t_pool* pool, void* block);
int __fastcall _shi_isBlockInUseFS(t_page* page, t_pool* pool, void* block);

void* __fastcall shi_allocSmallSize(t_pool* pool, unsigned int flags, unsigned long size);

/* pool */
t_pool* __stdcall MemPoolInit(unsigned int flags);
unsigned int __stdcall MemPoolSetPageSize(t_pool* pool, unsigned int size);
int __stdcall MemPoolSetBlockSizeFS(t_pool* pool, unsigned short size);
t_pool* __fastcall _shi_initPool(unsigned short fixed_size, unsigned long count, unsigned long reserve, unsigned long flags,
	void* address, unsigned long processes, unsigned long* process_ids, SECURITY_ATTRIBUTES* security, char const* name);
unsigned long __fastcall _shi_normalizePageSize(unsigned long size);
int __fastcall _shi_poolFree(t_pool* pool, int unknown);

/* region */
extern unsigned long shi_systemPage;
void shi_initRegion(void* segment, unsigned long reserved, unsigned long committed);
void* __fastcall _shi_sysAllocPool(t_pool* pool, unsigned long size, unsigned long flags);
t_pool* __fastcall shi_initPoolRegion(unsigned long size, unsigned long reserve, unsigned long flags, void* address,
	SECURITY_ATTRIBUTES* security);
int __fastcall _shi_sysFree(void* block);
int __fastcall _shi_sysFreePool(t_pool* pool, void* block);
void* _shi_sysAllocPool1(t_pool* pool, t_extent** ring, unsigned long size, unsigned long flags, int in_place);
void* __fastcall _shi_sysReallocPool(t_pool* pool, void* block, unsigned long size, unsigned long flags);
int __fastcall _shi_sysResizePool(t_pool* pool, void* block, unsigned long size, unsigned long flags);
unsigned long __fastcall _shi_sysSize(void* block);

/* syswin32 */
extern CRITICAL_SECTION _shi_mutexGlobal;
extern int _shi_mutexGlobalInit;
extern CRITICAL_SECTION _shi_mutexMovLock;
extern int _shi_mutexMovInit;
extern long _shi_mutexMovLockCount;
extern HANDLE _shi_mutexMov;
extern t_pool* shi_poolsToFree;

void* __fastcall _shi_sysAllocNear(unsigned long size);
int __fastcall _shi_sysFreeNear(void* block);
void* shi_commitOrReserve(t_pool* pool, void* address, unsigned long minimum, unsigned long* size, unsigned long flags);
int shi_decommitAndRelease(t_pool* pool, void* address, unsigned long size, unsigned long how, int committed);
void* shi_commit(void* address, unsigned long size);
int shi_decommit(void* address, unsigned long size);
int shi_release(void* address, unsigned long size, int committed, unsigned long* released);
unsigned long shi_getPageSize(void);
int __fastcall _shi_sysValidatePtr(void* address, unsigned long size, int flags);
int __fastcall _shi_sysValidateFunction(void* function);
t_pool* __fastcall _shi_registerShared(t_pool* pool, char const* name, int registered, int* known);
int __fastcall _shi_unregisterShared(t_pool* pool, int unknown);
t_pool* __fastcall _shi_sysAllocNamedShared(unsigned long size, unsigned long reserve, unsigned long flags, void* address,
	unsigned long processes, unsigned long* process_ids, SECURITY_ATTRIBUTES* security, char const* name);
int shi_registerRegion(t_pool* pool, unsigned long flags, SECURITY_ATTRIBUTES* security);
t_pool** __fastcall _shi_getNextPool(t_pool* pool);
void __fastcall shi_delNextPool(t_pool* pool);
t_shared* __fastcall shi_insertSharedPool(t_pool* pool, HANDLE mapping);
void __fastcall shi_deleteSharedPool(t_shared* shared);
t_shared* __fastcall shi_findSharedPool(t_pool* pool);
int __fastcall shi_createAndEnterMutexShr(HANDLE* mutex, char const* name, int* initialized);
int __fastcall shi_initPoolMutexShr(t_pool* pool, SECURITY_ATTRIBUTES* security);
void __fastcall shi_termPoolMutexShr(t_pool* pool);
int __fastcall shi_enterPoolMutexShr(t_pool* pool);
void __fastcall shi_leavePoolMutexShr(t_pool* pool);
int __stdcall _shi_enterCriticalSection(void);
void __stdcall _shi_leaveCriticalSection(void);
int __cdecl _shi_createAndEnterMutex(CRITICAL_SECTION* mutex, int* initialized);
int __cdecl shi_enterPoolMutexSafely(t_pool* pool);
int __cdecl shi_enterPoolInitMutexReader(void);
void __cdecl shi_leavePoolInitMutexReader(void);
int __cdecl shi_enterPoolInitMutexWriter(t_pool* pool);
void __cdecl shi_leavePoolInitMutexWriter(void);
unsigned long __fastcall _shi_getCurrentThreadID(void);
int __cdecl shi_isNT(void);

/* task */
extern t_task _shi_TaskRecord;
void __cdecl shi_notSMP(void);
void __fastcall _shi_taskRemovePool(t_pool* pool);
t_thread_context* __fastcall _shi_getCurrentThreadContext(t_task* task, int create);
void __fastcall _shi_deleteThreadContext(t_task* task, t_thread_context* context);

/* error */
int __fastcall _shi_invokeErrorHandler1(t_pool* pool, int code);
int __stdcall MemDefaultErrorHandler(t_error* error);
char const* __fastcall _shi_getString(int code);
int __fastcall _shi_detectErrorRecursion(t_task* task, t_error* error, int depth);
void __stdcall MemErrorUnwind(void);

/* check */
int __fastcall _shi_validateFreeLists(t_pool* pool);
int __stdcall MemPoolCheck(t_pool* pool);
int __stdcall MemCheckPtr(t_pool* pool, void* block);

/* iowinapi */
int __fastcall _shi_sysReportError(char const* text, int can_retry, t_task* task, t_error* error);

#ifdef __cplusplus
}

void* __cdecl shi_New(unsigned long size, unsigned int flags, t_pool* pool);
#endif

/* Take the lock of a pool. A shared pool whose mutex is gone ends the function with `failed`. */
#define LOCK_POOL(pool, failed) \
	if ((pool)->flags & POOL_LOCKED) \
	{ \
		if ((pool)->flags & POOL_SHARED) \
		{ \
			if (!shi_enterPoolMutexShr(pool)) \
				return failed; \
		} \
		else \
			EnterCriticalSection(&(pool)->lock); \
		(pool)->lock_count++; \
	}

#define UNLOCK_POOL(pool) \
	if ((pool)->flags & POOL_LOCKED) \
	{ \
		(pool)->lock_count--; \
		if ((pool)->flags & POOL_SHARED) \
			shi_leavePoolMutexShr(pool); \
		else \
			LeaveCriticalSection(&(pool)->lock); \
	}

#define CHECK_POOL(pool, failed) \
	if ((pool)->magic != POOL_MAGIC) \
	{ \
		_shi_invokeErrorHandler1(0, ERROR_BAD_POOL); \
		return failed; \
	}

/* The one task of a program. */
#define TASK (&_shi_TaskRecord)

/* The lock around the variables that all pools share. */
#define LOCK_GLOBAL() _shi_createAndEnterMutex(&_shi_mutexGlobal, &_shi_mutexGlobalInit)
#define UNLOCK_GLOBAL() LeaveCriticalSection(&_shi_mutexGlobal)

/* The lock around the moveable blocks, among processes also a mutex of Windows. */
#define LOCK_MOVEABLE(failed) \
	if (!_shi_createAndEnterMutex(&_shi_mutexMovLock, &_shi_mutexMovInit) \
		|| (_shi_mutexMov && WaitForSingleObject(_shi_mutexMov, INFINITE) != WAIT_OBJECT_0)) \
		return failed; \
	_shi_mutexMovLockCount++

#define UNLOCK_MOVEABLE() \
	_shi_mutexMovLockCount--; \
	if (_shi_mutexMov) \
		ReleaseMutex(_shi_mutexMov); \
	LeaveCriticalSection(&_shi_mutexMovLock)

/* The place of a pool in the list of its task: a shared pool lies elsewhere in each process and keeps it outside. */
#define NEXT_POOL(pool) ((pool)->flags & POOL_SHARED ? _shi_getNextPool(pool) : &(pool)->next)

#endif
