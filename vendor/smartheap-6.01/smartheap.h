/*
 * What SmartHeap offers to programs: the functions that its DLLs export. The program has the release version of some of them.
 *
 * The names, the calling convention and the number of parameters are the maker's: the DLLs of versions 5.0 to 6.01.3 show them, and
 * the debugging DLL HA312W32.DLL those of the last part. What the parameters and the results are is read from the code where the
 * program or a DLL has it. For most of the debugging functions it is only what the name says. The names of types and parameters
 * are ours.
 *
 * Evidence: the maker's files had about as many declarations as these in front of the code. Visual C++ 5.0 numbers all names in the
 * order in which it meets them, and at some places a multiple of 256 decides which of two operands comes first
 * (README.md, "The number of declarations").
 */
#ifndef SMARTHEAP_H
#define SMARTHEAP_H

#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct _SHI_Pool t_pool;
typedef struct t_handle t_handle;
typedef struct t_error t_error;
typedef struct t_pool_entry t_pool_entry;
typedef struct t_pool_info t_pool_info;
typedef int (__stdcall* t_error_handler)(t_error* error);

/* The pool that `malloc` and operator new take from. */
extern t_pool* MemDefaultPool;
extern unsigned short MemDefaultPoolBlockSizeFS;
extern unsigned long MemDefaultPoolPageSize;
extern unsigned long MemDefaultPoolFlags;
t_pool* __stdcall MemInitDefaultPool(void);
int __stdcall MemFreeDefaultPool(void);

/* The library, the process and its tasks. */
unsigned int __stdcall MemVersion(void);
int __stdcall MemRegisterTask(void);
int __stdcall MemUnregisterTask(void);
unsigned long __stdcall MemProcessSetGrowIncrement(unsigned long size);
unsigned long __stdcall MemProcessSetFreeBytes(unsigned long size);
unsigned long __stdcall MemProcessSetLargeBlockThreshold(unsigned long size);

/* Pools. */
t_pool* __stdcall MemPoolInit(unsigned int flags);
t_pool* __stdcall MemPoolInitFS(unsigned short size, unsigned long count, unsigned int flags);
t_pool* __stdcall MemPoolInitRegion(void* address, unsigned long reserve, unsigned int flags);
t_pool* __stdcall MemPoolInitRegionEx(void* address, unsigned long reserve, unsigned int flags, SECURITY_ATTRIBUTES* security);
t_pool* __stdcall MemPoolInitNamedShared(char const* name, unsigned long reserve, unsigned int flags);
t_pool* __stdcall MemPoolInitNamedSharedEx(void* address, unsigned long processes, unsigned long* process_ids,
	SECURITY_ATTRIBUTES* security, char const* name, unsigned long reserve, unsigned int flags);
t_pool* __stdcall MemPoolAttachShared(t_pool* pool, char const* name);
int __stdcall MemPoolFree(t_pool* pool);
int __stdcall MemPoolLock(t_pool* pool);
int __stdcall MemPoolUnlock(t_pool* pool);
unsigned int __stdcall MemPoolSetPageSize(t_pool* pool, unsigned int size);
int __stdcall MemPoolSetBlockSizeFS(t_pool* pool, unsigned short size);
int __stdcall MemPoolSetSmallBlockSize(t_pool* pool, unsigned short size);
int __stdcall MemPoolSetSmallBlockAllocator(t_pool* pool, int allocator);
unsigned long __stdcall MemPoolSetFloor(t_pool* pool, unsigned long size);
unsigned long __stdcall MemPoolSetCeiling(t_pool* pool, unsigned long size);
unsigned long __stdcall MemPoolSetGrowIncrement(t_pool* pool, unsigned long size);
unsigned long __stdcall MemPoolSetFreeBytes(t_pool* pool, unsigned long size);
void __stdcall MemPoolSetHighThreads(t_pool* pool, int high);
unsigned long __stdcall MemPoolPreAllocate(t_pool* pool, unsigned long size, int kind);
int __stdcall MemPoolPreAllocateHandles(t_pool* pool, unsigned long count);
unsigned long __stdcall MemPoolShrink(t_pool* pool);
unsigned long __stdcall MemPoolSize(t_pool* pool);
unsigned long __stdcall MemPoolCount(t_pool* pool);
int __stdcall MemPoolCheck(t_pool* pool);
int __stdcall MemPoolWalk(t_pool* pool, t_pool_entry* entry);
int __stdcall MemPoolInfo(t_pool* pool, void* block, t_pool_info* info);
int __stdcall MemPoolFirst(t_pool_info* info, int details);
int __stdcall MemPoolNext(t_pool_info* info, int details);

/* Blocks: of any size, of the one size of the pool, and moveable ones, which a handle finds. */
void* __stdcall MemAllocPtr(t_pool* pool, unsigned long size, unsigned int flags);
void* __stdcall MemReAllocPtr(void* block, unsigned long size, unsigned int flags);
int __stdcall MemFreePtr(void* block);
unsigned long __stdcall MemSizePtr(void* block);
int __stdcall MemCheckPtr(t_pool* pool, void* block);
void* __stdcall MemAllocFS(t_pool* pool);
int __stdcall MemFreeFS(void* block);
t_handle* __stdcall MemAlloc(t_pool* pool, unsigned int flags, unsigned long size);
t_handle* __stdcall MemReAlloc(t_handle* handle, unsigned long size, unsigned int flags);
int __stdcall MemFree(t_handle* handle);
void* __stdcall MemLock(t_handle* handle);
unsigned int __stdcall MemUnlock(t_handle* handle);
void* __stdcall MemFix(t_handle* handle);
unsigned int __stdcall MemUnfix(t_handle* handle);
unsigned int __stdcall MemLockCount(t_handle* handle);
int __stdcall MemIsMoveable(t_handle* handle);
unsigned long __stdcall MemSize(t_handle* handle);
unsigned long __stdcall MemSizeRequested(t_handle* handle);
t_handle* __stdcall MemHandle(void* block);

/* Errors. */
int __stdcall MemDefaultErrorHandler(t_error* error);
t_error_handler __stdcall MemSetErrorHandler(t_error_handler handler);
void __stdcall MemErrorUnwind(void);

/* The debugging version: each of these functions once more, with the line that calls it. */
int __stdcall _dbgMemRegisterTask(char const* file, int line);
int __stdcall _dbgMemUnregisterTask(char const* file, int line);
t_pool* __stdcall _dbgMemPoolInit(unsigned int flags, char const* file, int line);
t_pool* __stdcall _dbgMemPoolInitFS(unsigned short size, unsigned long count, unsigned int flags, char const* file, int line);
t_pool* __stdcall _dbgMemPoolInitRegion(void* address, unsigned long reserve, unsigned int flags, char const* file, int line);
t_pool* __stdcall _dbgMemPoolInitRegionEx(void* address, unsigned long reserve, unsigned int flags, SECURITY_ATTRIBUTES* security,
	char const* file, int line);
t_pool* __stdcall _dbgMemPoolInitNamedShared(char const* name, unsigned long reserve, unsigned int flags,
	char const* file, int line);
t_pool* __stdcall _dbgMemPoolInitNamedSharedEx(void* address, unsigned long processes, unsigned long* process_ids,
	SECURITY_ATTRIBUTES* security, char const* name, unsigned long reserve, unsigned int flags, char const* file, int line);
t_pool* __stdcall _dbgMemPoolAttachShared(t_pool* pool, char const* name, char const* file, int line);
int __stdcall _dbgMemPoolFree(t_pool* pool, char const* file, int line);
int __stdcall _dbgMemPoolLock(t_pool* pool, char const* file, int line);
int __stdcall _dbgMemPoolUnlock(t_pool* pool, char const* file, int line);
unsigned int __stdcall _dbgMemPoolSetPageSize(t_pool* pool, unsigned int size, char const* file, int line);
int __stdcall _dbgMemPoolSetBlockSizeFS(t_pool* pool, unsigned short size, char const* file, int line);
int __stdcall _dbgMemPoolSetSmallBlockSize(t_pool* pool, unsigned short size, char const* file, int line);
unsigned long __stdcall _dbgMemPoolSetFloor(t_pool* pool, unsigned long size, char const* file, int line);
unsigned long __stdcall _dbgMemPoolSetCeiling(t_pool* pool, unsigned long size, char const* file, int line);
unsigned long __stdcall _dbgMemPoolPreAllocate(t_pool* pool, unsigned long size, int kind, char const* file, int line);
int __stdcall _dbgMemPoolPreAllocateHandles(t_pool* pool, unsigned long count, char const* file, int line);
unsigned long __stdcall _dbgMemPoolShrink(t_pool* pool, char const* file, int line);
unsigned long __stdcall _dbgMemPoolSize(t_pool* pool, char const* file, int line);
unsigned long __stdcall _dbgMemPoolCount(t_pool* pool, char const* file, int line);
int __stdcall _dbgMemPoolCheck(t_pool* pool, char const* file, int line);
int __stdcall _dbgMemPoolWalk(t_pool* pool, t_pool_entry* entry, char const* file, int line);
int __stdcall _dbgMemPoolInfo(t_pool* pool, void* block, t_pool_info* info, char const* file, int line);
int __stdcall _dbgMemPoolFirst(t_pool_info* info, int details, char const* file, int line);
int __stdcall _dbgMemPoolNext(t_pool_info* info, int details, char const* file, int line);
void* __stdcall _dbgMemAllocPtr(t_pool* pool, unsigned long size, unsigned int flags, char const* file, int line);
void* __stdcall _dbgMemReAllocPtr(void* block, unsigned long size, unsigned int flags, char const* file, int line);
int __stdcall _dbgMemFreePtr(void* block, char const* file, int line);
unsigned long __stdcall _dbgMemSizePtr(void* block, char const* file, int line);
int __stdcall _dbgMemCheckPtr(t_pool* pool, void* block, char const* file, int line);
void* __stdcall _dbgMemAllocFS(t_pool* pool, char const* file, int line);
int __stdcall _dbgMemFreeFS(void* block, char const* file, int line);
t_handle* __stdcall _dbgMemAlloc(t_pool* pool, unsigned int flags, unsigned long size, char const* file, int line);
t_handle* __stdcall _dbgMemReAlloc(t_handle* handle, unsigned long size, unsigned int flags, char const* file, int line);
int __stdcall _dbgMemFree(t_handle* handle, char const* file, int line);
void* __stdcall _dbgMemLock(t_handle* handle, char const* file, int line);
unsigned int __stdcall _dbgMemUnlock(t_handle* handle, char const* file, int line);
void* __stdcall _dbgMemFix(t_handle* handle, char const* file, int line);
unsigned int __stdcall _dbgMemUnfix(t_handle* handle, char const* file, int line);
unsigned int __stdcall _dbgMemLockCount(t_handle* handle, char const* file, int line);
int __stdcall _dbgMemIsMoveable(t_handle* handle, char const* file, int line);
unsigned long __stdcall _dbgMemSize(t_handle* handle, char const* file, int line);
unsigned long __stdcall _dbgMemSizeRequested(t_handle* handle, char const* file, int line);
t_handle* __stdcall _dbgMemHandle(void* block, char const* file, int line);
void* __stdcall _dbgMemReference(t_handle* handle, char const* file, int line);

/* What only the debugging version has: for a pool or a block, */
int __stdcall _dbgMemPoolSetName(t_pool* pool, char const* name, char const* file, int line);
int __stdcall _dbgMemPoolSetCheckFrequency(t_pool* pool, int frequency, char const* file, int line);
int __stdcall _dbgMemPoolSetDeferQueueLen(t_pool* pool, int length, char const* file, int line);
int __stdcall _dbgMemPoolDeferFreeing(t_pool* pool, int defer, char const* file, int line);
int __stdcall _dbgMemPoolFreeDeferred(t_pool* pool, char const* file, int line);
int __stdcall _dbgMemProtectPtr(void* block, int access, char const* file, int line);
int __stdcall _dbgMemPtrInfo(void* block, void* info, char const* file, int line);
int __stdcall _dbg_MemPoolInfo(t_pool* pool, void* info, char const* file, int line);
int __stdcall _dbg_MemCheckPtr(t_pool* pool, void* block, int flags, char const* file, int line);
/* for all of them (the parameters have no names here, because a name counts: README.md, "The number of declarations"), */
int __stdcall _dbgMemFreeDeferred(char const*, int);
int __stdcall _dbgMemReportLeakage(t_pool*, unsigned long, unsigned long, char const*, int);
int __stdcall _dbgMemBreakpoint(char const*, int);
int __stdcall _dbgMemCheckAll(char const*, int);
unsigned long __stdcall _dbgMemTotalSize(char const*, int);
unsigned long __stdcall _dbgMemTotalCount(char const*, int);
int __stdcall _dbgMemSettingsInfo(void*, char const*, int);
/* and how it works. */
int __stdcall dbgMemSetSafetyLevel(int level);
int __stdcall dbgMemSetStackChecking(int level);
int __stdcall dbgMemSetCallstackChains(int count);
int __stdcall dbgMemSetGuardSize(int size);
int __stdcall dbgMemSetGuardFill(int fill);
int __stdcall dbgMemSetFreeFill(int fill);
int __stdcall dbgMemSetInUseFill(int fill);
int __stdcall dbgMemSuppressFreeFill(int suppress);
int __stdcall dbgMemSetCheckpoint(int checkpoint);
int __stdcall dbgMemSetCheckFrequency(int frequency);
int __stdcall dbgMemScheduleChecking(int from, int to, int frequency);
int __stdcall dbgMemDeferFreeing(int defer);
int __stdcall dbgMemSetDeferQueueLen(int length);
int __stdcall dbgMemSetDeferSizeThreshold(int size);
int __stdcall dbgMemReallocMoves(int moves);
int __stdcall dbgMemReportWrongTaskRef(int report);
int __stdcall dbgMemSetEntryHandler(void* handler);
int __stdcall dbgMemSetExitHandler(void* handler);
int __stdcall dbgMemSetDefaultErrorOutput(int output, char const* file);
int __stdcall dbgMemFormatErrorInfo(t_error* error, char* text, int size);
int __stdcall dbgMemFormatCall(t_error* error, char* text, int size);

#ifdef __cplusplus
}
#endif

#endif
