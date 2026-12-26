/* The C1XX.DLL of a copied toolchain. CL loads it as the first pass; it loads the real one, C1XX_real.dll beside it, and
 * forwards both of its functions. With VC6_MEMORY=name in the environment it writes what the pass takes of its memory:
 *
 *   name.bin   a number of 32 bits for each request, in order: bytes * 16 + from where
 *   name.txt   the lines and the classes, their fields parted by tabs. A request has the number of its place in name.bin:
 *                line REQUEST NUMBER           from here on the pass reads this line of the unit's own source; 0: another file
 *                class REQUEST ADDRESS NAME    this request is the record of a class, so many bytes behind the start of the heap
 *                end REQUESTS
 *
 * The pass keeps what it knows in one heap, which only grows. Small records come from ten pools, and a pool takes a new
 * block from the heap when it is used up:
 *
 *      heap    | block of pool 0 | block of pool 1 | ... | record | record | block of pool 4 | record ...
 *                ^ next, left -> |                                                             ^ next
 *
 * No place in the code hands out all of it: in most places the code for it was expanded. So a hook stands at each instruction
 * that changes one of these pointers (sites.h, made by homm4.vc6.memory from the code of the DLL), and it compares them with
 * what they were at the last hook. What has moved was taken in between.
 */
#include "hook.h"
#include "places.h"

enum { POOLS = 10, HEAP = 10, FIRST = 11 };     /* from where: a pool, the heap itself; FIRST: the pool `bytes` gets its first block */
enum { CLASS_RECORD = 48 };

typedef struct { Byte *next; Dword left, unknown[2]; } Pool;
typedef struct { Byte *next, *limit, *start; Dword unknown[5]; } Heap;

#define POOL ((const Pool *)(real + PLACE_pools))
#define THE_HEAP ((const Heap *)(real + PLACE_heaps))

typedef struct { Dword *items; int count, size; } List;

static char output[MAX_PATH];
static List requests, lines, records;           /* lines: request, line. records: request, address */
static int written, confused;

static void add(List *list, Dword item)
{
    if (list->count == list->size) {
        list->size = list->size ? 2 * list->size : 0x10000;
        list->items = (Dword *)realloc(list->items, list->size * sizeof item);
        if (!list->items) exit(fail("no memory for", output));
    }
    list->items[list->count++] = item;
}

/* ---- the requests ---------------------------------------------------------------------------------------------- */

/* The sources that are open, each inside of the one before, with the block that was read last, the lines of the two ends of the block,
 * and the line of the last identifier. */
static struct { int handle; const char *block; int size, firstLine, nextLine, line; } files[256];
static int nested;

static Pool lastPools[POOLS];
static Byte *lastNext;
static struct { int waits, pool; Dword wanted; } block;         /* a pool has a new block, and the heap has not told yet */
static Dword wanted;

static void request(Dword from, Dword bytes, Byte *address)
{
    static int line;
    int now = nested == 1 ? files[0].line : 0;
    if (now != line || !requests.count)
        add(&lines, requests.count), add(&lines, line = now);
    if (from == HEAP && bytes == CLASS_RECORD)
        add(&records, requests.count), add(&records, (Dword)address);
    add(&requests, bytes << 4 | from);
}

/* What was taken since the last hook. */
static void look(void)
{
    const Byte *end;
    Dword bytes;
    int i;
    for (i = 0; i < POOLS; ++i) {
        const Pool now = POOL[i], before = lastPools[i];
        if (now.next == before.next && now.left == before.left) continue;
        lastPools[i] = now;
        if (now.next > before.next && now.next - before.next == (long)(before.left - now.left))
            request(i, now.next - before.next, before.next);
        else if (now.next) {
            confused |= block.waits;
            block.waits = 1, block.pool = i, block.wanted = wanted;
        }
    }
    if (THE_HEAP->next == lastNext) return;
    bytes = THE_HEAP->next - lastNext;
    if (bytes >= 0x100000) {                                    /* the heap of a precompiled header, or the first one */
        requests.count = lines.count = records.count = 0;
        block.waits = 0;
    } else if (block.waits) {
        const Pool *pool = &lastPools[block.pool];
        end = pool->next + pool->left;
        confused |= end != THE_HEAP->next;
        if (block.wanted == 1) request(FIRST, block.pool, 0);
        if (pool->next > lastNext) request(block.pool, pool->next - lastNext, lastNext);
        block.waits = 0;
    } else
        request(HEAP, bytes, lastNext);
    lastNext = THE_HEAP->next;
}

static void __cdecl onChange(Registers *r)
{
    look();
}

static void __cdecl onRefill(Registers *r)
{
    look();
    wanted = STACK(r, 4);
}

/* ---- the line of the unit's own source ------------------------------------------------------------------------ */

static int newlines(const char *from, const char *to)
{
    int count = 0;
    while (from < to) count += *from++ == '\n';
    return count;
}

static int (__cdecl *readReal)(int, void *, unsigned);
static int (__cdecl *closeReal)(int);

static int __cdecl readSource(int handle, void *block, unsigned size)
{
    int found = readReal(handle, block, size), i;
    look();
    for (i = nested - 1; i >= 0 && files[i].handle != handle; --i)
        ;
    if (found < 0) return found;
    if (i < 0) {
        if (nested == COUNT(files)) exit(fail("too many open files in", output));
        i = nested++;
        files[i].handle = handle, files[i].nextLine = files[i].line = 1;
    }
    files[i].block = (const char *)block, files[i].size = found;
    files[i].firstLine = files[i].nextLine;
    files[i].nextLine += newlines(files[i].block, files[i].block + found);
    return found;
}

static int __cdecl closeSource(int handle)
{
    look();
    if (nested && files[nested - 1].handle == handle) --nested;
    return closeReal(handle);
}

static void __cdecl onIdentifier(Registers *r)
{
    const char *at = (const char *)r->edi;
    int i;
    look();
    for (i = nested - 1; i >= 0; --i)
        if (files[i].block <= at && at < files[i].block + files[i].size) {
            files[i].line = files[i].firstLine + newlines(files[i].block, at);
            break;
        }
}

/* ---- the end ------------------------------------------------------------------------------------------------------ */

static int inHeap(const void *at)
{
    return THE_HEAP->start <= (const Byte *)at && (const Byte *)at < THE_HEAP->next;
}

/* The name of a class or struct, if the record is that of one. */
static const char *nameOf(const Byte *record)
{
    Dword kind = SHORT_AT(record, 0) & 0xffff;
    const Byte *symbol = *(const Byte **)(record + 8);
    const char *name;
    if ((kind != 0x3004 && kind != 0x2004) || !inHeap(symbol)) return 0;
    name = *(const char **)(symbol + 4);
    return inHeap(name) ? name : 0;
}

static void write(void)
{
    char path[MAX_PATH + 4];
    const char *name;
    FILE *file;
    int i;
    sprintf(path, "%s.bin", output);
    file = fopen(path, "wb");
    if (!file || fwrite(requests.items, 4, requests.count, file) != (size_t)requests.count) exit(fail("cannot write", path));
    fclose(file);
    sprintf(path, "%s.txt", output);
    file = fopen(path, "wb");
    if (!file) exit(fail("cannot write", path));
    for (i = 0; i < lines.count; i += 2)
        fprintf(file, "line\t%lu\t%lu\n", lines.items[i], lines.items[i + 1]);
    for (i = 0; i < records.count; i += 2)
        if ((name = nameOf((const Byte *)records.items[i + 1])) != 0)
            fprintf(file, "class\t%lu\t%lu\t%s\n", records.items[i], records.items[i + 1] - (Dword)THE_HEAP->start, name);
    fprintf(file, "end\t%d\n", requests.count);
    fclose(file);
    ++written;
}

/* The pass gives its heap back when it is done, in two calls. Before the first one the names still stand there. */
static BOOL (WINAPI *freeReal)(void *, DWORD, DWORD);

static BOOL WINAPI freeMemory(void *at, DWORD size, DWORD kind)
{
    if (at && at == THE_HEAP->start && requests.count) {
        look();
        write();
        requests.count = lines.count = records.count = 0;
    }
    return freeReal(at, size, kind);
}

/* ---- the two functions of a pass ----------------------------------------------------------------------------------- */

/* Put a function of ours in the place of one that the real DLL imports. */
static int import(const char *name, void *ours, void *theirs)
{
    const IMAGE_NT_HEADERS *headers = (const IMAGE_NT_HEADERS *)(real + ((const IMAGE_DOS_HEADER *)real)->e_lfanew);
    const IMAGE_IMPORT_DESCRIPTOR *dll = (const IMAGE_IMPORT_DESCRIPTOR *)
        (real + headers->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);
    DWORD old;
    int i;
    for (; dll->Name; ++dll) {
        const Dword *names = (const Dword *)(real + dll->Characteristics);
        Dword *places = (Dword *)(real + (Dword)dll->FirstThunk);
        for (i = 0; names[i]; ++i)
            if (!(names[i] & IMAGE_ORDINAL_FLAG32) && !strcmp((const char *)(real + names[i] + 2), name)) {
                if (!VirtualProtect(places + i, 4, PAGE_READWRITE, &old)) return fail("no memory for", name);
                *(Dword *)theirs = places[i];
                places[i] = (Dword)ours;
                return 0;
            }
    }
    return fail("C1XX.DLL does not import", name);
}

static const Hook hooks[] = {
    {HOOK_refillPool, onRefill},
    {HOOK_takeFromHeap, onChange},
    {HOOK_takeFromPool, onChange},
    {HOOK_copyToHeap, onChange},
    {HOOK_identifierRead, onIdentifier},
#include "sites.h"
};

static int start(void)
{
    int i;
    if (load("C1XX.DLL") || import("VirtualFree", freeMemory, &freeReal) || import("_read", readSource, &readReal)
        || import("_close", closeSource, &closeReal))
        return 1;
    for (i = 0; i < COUNT(hooks); ++i)
        if (install(&hooks[i], hooks[i].handler, 0)) return 1;
    return 0;
}

int __stdcall InvokeCompilerPass(int argc, char **argv, int last)
{
    int code;
    if (GetEnvironmentVariableA("VC6_MEMORY", output, sizeof output) ? start() : load("C1XX.DLL"))
        return 2;
    code = ((Invoke)GetProcAddress((HMODULE)real, "_InvokeCompilerPass@12"))(argc, argv, last);
    if (output[0] && !code) {
        if (confused) return fail("the pointers of the pools do not agree in", output), 2;
        if (!written) return fail("the first pass kept its heap:", output), 2;
    }
    return code;
}

int __stdcall AbortCompilerPass(int code)
{
    return load("C1XX.DLL") ? 0 : ((Abort)GetProcAddress((HMODULE)real, "_AbortCompilerPass@4"))(code);
}
