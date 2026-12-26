/* What the two DLLs of a copied toolchain have in common: each loads the real one, which stands beside it, and changes it in
 * memory so that it calls us at some places.
 *
 * The places come from the table of homm4.vc6.places. No file here holds an address, and a hook goes in only where the
 * expected bytes stand.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef int (__stdcall *Invoke)(int, char **, int);
typedef int (__stdcall *Abort)(int);
typedef unsigned char Byte;
typedef unsigned long Dword;

static Byte *real;

#define DWORD_AT(base, offset) (*(Dword *)((Byte *)(base) + (offset)))
#define SHORT_AT(base, offset) (*(short *)((Byte *)(base) + (offset)))
#define COUNT(list) ((int)(sizeof list / sizeof *list))

static int fail(const char *what, const char *which)
{
    printf("shim: %s %s\n", what, which);
    fflush(stdout);
    return 1;
}

/* Load the real DLL: for C2.DLL that is C2_real.dll. */
static int load(const char *dll)
{
    char path[MAX_PATH];
    HMODULE self = GetModuleHandleA(dll);
    if (real) return 0;
    if (!self || !GetModuleFileNameA(self, path, sizeof path - 8) || !strrchr(path, '.'))
        return fail("cannot find", dll);
    strcpy(strrchr(path, '.'), "_real.dll");
    real = (Byte *)LoadLibraryA(path);
    return real ? 0 : fail("cannot load", path);
}

/* The registers as `pushfd; pushad` leave them, where the code goes on, and the stack above. */
typedef struct { Dword edi, esi, ebp, esp, ebx, edx, ecx, eax, flags, resume, stack[1]; } Registers;

#define STACK(r, offset) ((r)->stack[(offset) / 4])

typedef void (__cdecl *Handler)(Registers *);

typedef struct {
    const char *name;
    Dword rva;
    int size;                                   /* of the whole instructions that the jump covers */
    const char *bytes, *mask;                   /* mask: 0 where an address stands */
    Handler handler;
} Hook;

static void relative(Byte *at, Byte opcode, const Byte *to)
{
    at[0] = opcode;
    *(long *)(at + 1) = (long)(to - (at + 5));
}

/* Memory for the code of a hook. */
static Byte *room(int size)
{
    enum { PAGE = 0x10000 };
    static Byte *page;
    static int used = PAGE;
    if (used + size > PAGE) {
        page = (Byte *)VirtualAlloc(0, PAGE, MEM_COMMIT, PAGE_EXECUTE_READWRITE);
        used = 0;
        if (!page) return 0;
    }
    used += size;
    return page + used - size;
}

/* place: jmp stub.  stub: push rest; save; handler(registers) for each; restore; ret.  rest: the instructions that stood
 * at the place; jmp back. A handler can change the registers, and with `resume` where the code goes on. */
static int install(const Hook *hook, Handler first, Handler second)
{
    static const Byte save[] = {0x9c, 0x60}, argument[] = {0x54}, drop[] = {0x83, 0xc4, 0x04}, restore[] = {0x61, 0x9d, 0xc3};
    Byte *place = real + hook->rva, *stub, *at;
    Handler handlers[2];
    Dword old;
    int i;
    for (i = 0; i < hook->size; ++i)
        if (hook->mask[i] && place[i] != (Byte)hook->bytes[i])
            return fail("other bytes at", hook->name);
    at = stub = room(64);
    if (!stub || !VirtualProtect(place, hook->size, PAGE_EXECUTE_READWRITE, &old))
        return fail("no memory for", hook->name);
    handlers[0] = first, handlers[1] = second;
    *at++ = 0x68, at += 4;
    memcpy(at, save, sizeof save), at += sizeof save;
    for (i = 0; i < 2; ++i) {
        if (!handlers[i]) continue;
        memcpy(at, argument, sizeof argument), at += sizeof argument;
        relative(at, 0xe8, (const Byte *)handlers[i]), at += 5;
        memcpy(at, drop, sizeof drop), at += sizeof drop;
    }
    memcpy(at, restore, sizeof restore), at += sizeof restore;
    *(Dword *)(stub + 1) = (Dword)at;
    memcpy(at, place, hook->size), at += hook->size;
    relative(at, 0xe9, place + hook->size);
    relative(place, 0xe9, stub);
    return 0;
}
