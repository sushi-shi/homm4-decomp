/* The C2.DLL of a copied toolchain. CL loads it as the second pass; it loads the real one, C2_real.dll beside it,
 * and forwards both of its functions. What else it does is said in the environment, file names without a folder:
 *
 *   VC6_SAVE=il       copy what the first pass wrote to ilin, ilgl, ilsy and ilex
 *   VC6_FEED=il       put such copies in place of what the first pass wrote
 *   VC6_TRACE=file    write what the inline pass does, a line for each event (homm4.vc6.trace reads it)
 *   VC6_BREAK=1       leave out an option: the object must then differ
 *
 * places.h is made by homm4.vc6.shim from the table of places: this file holds no address. A hook goes in only
 * where the expected bytes stand.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "places.h"

typedef int (__stdcall *Invoke)(int, char **, int);
typedef int (__stdcall *Abort)(int);
typedef unsigned char Byte;
typedef unsigned long Dword;

static Byte *real;
static FILE *trace;

#define DWORD_AT(base, offset) (*(Dword *)((Byte *)(base) + (offset)))
#define SHORT_AT(base, offset) (*(short *)((Byte *)(base) + (offset)))

static int fail(const char *what, const char *which)
{
    printf("shim: %s %s\n", what, which);
    fflush(stdout);
    return 1;
}

/* ---- the events of the inline pass --------------------------------------------------------------------------- */

/* The registers as `pushfd; pushad` leave them, and the stack above. */
typedef struct { Dword edi, esi, ebp, esp, ebx, edx, ecx, eax, flags, stack[1]; } Registers;

#define STACK(r, offset) ((r)->stack[(offset) / 4])

/* A function symbol: name, cost, two words of flags. The record of a function of another unit ends before the cost. */
static void symbol(Byte *s)
{
    fprintf(trace, "\t%s", *(char **)(s + 0x18));
    if (DWORD_AT(s, 0x36) & 0x4000)
        fprintf(trace, "\t%d\t%lx\t%lx", SHORT_AT(s, 0x6d), DWORD_AT(s, 0x73), DWORD_AT(s, 0x14));
}

static void __cdecl onRoot(Registers *r)
{
    fprintf(trace, "root\t%lx", DWORD_AT(r->esi, 0x34));
    symbol(*(Byte **)r->esi);
    fprintf(trace, "\n");
}

static void __cdecl onCall(Registers *r)
{
    Byte *operand = (Byte *)r->esi, *callee = 0, *value;
    if (operand[8] == 4) {                                              /* a function */
        callee = *(Byte **)(operand + 0x14);
        if (callee[4] != 4) callee = 0;
    } else if (operand[8] == 2) {                                       /* a pointer that is known to point to one */
        value = *(Byte **)(*(Byte **)(operand + 0x14) + 8);
        value = *(Byte **)value;
        if (value && value[4] == 4) callee = value;
    }
    fprintf(trace, "call\t%lu\t%lu\t%lx", SHORT_AT(r->ebp, 0x10) & 0xffffUL, STACK(r, 0x38), STACK(r, 0x18));
    if (callee) symbol(callee);
    fprintf(trace, "\n");
}

static void __cdecl onListed(Registers *r)
{
    fprintf(trace, "listed\n");
}

static void __cdecl onSite(Registers *r)
{
    fprintf(trace, "site\t%lu\t%ld\t%ld\t%ld\t%lu\t%lu", STACK(r, 0x34), STACK(r, 0x30), STACK(r, 0x48),
            DWORD_AT(real, PLACE_inlineRunningSize), r->ecx, DWORD_AT(r->ebx, 8) & 0xff);
    symbol((Byte *)r->edi);
    fprintf(trace, "\n");
}

static void __cdecl onStatement(Registers *r)
{
    fprintf(trace, "statement\n");
}

static void __cdecl onArgument(Registers *r)
{
    fprintf(trace, "argument\n");
}

/* The copy: its state, and whether it returns an object, for which one of the first two parameters stands. */
static void __cdecl onCopy(Registers *r)
{
    Byte *tuple = *(Byte **)(**(Byte ***)(r->eax + 8) + 0x1c), *operand;
    int i, object = 0;
    while (tuple && tuple[8] != 0x17)
        tuple = *(Byte **)tuple;
    operand = tuple ? *(Byte **)(tuple + 0x18) : 0;
    for (i = 0; operand && i < 2; ++i, operand = *(Byte **)operand)
        if (!strcmp(*(char **)(**(Byte ***)(operand + 0x14) + 0x18), "___$ReturnUdt"))
            object = 1;
    fprintf(trace, "copy\t%lx\t%d\n", DWORD_AT(r->eax, 0x34), object);
}

static void __cdecl onExpanded(Registers *r)
{
    fprintf(trace, "expanded\t%lu\n", STACK(r, 0x34));
}

/* ---- hooks --------------------------------------------------------------------------------------------------- */

typedef struct {
    const char *name;
    Dword rva;
    int size;                                   /* of the whole instructions that the jump covers */
    const char *bytes, *mask;                   /* mask: 0 where an address stands */
    void (__cdecl *handler)(Registers *);
} Hook;

static const Hook hooks[] = {
    {HOOK_inlineRoot, onRoot},
    {HOOK_inlineCallTuple, onCall},
    {HOOK_inlineCandidateListed, onListed},
    {HOOK_inlineArgumentRefusal, onArgument},
    {HOOK_inlineSiteTest, onSite},
    {HOOK_inlineContextRefusal, onStatement},
    {HOOK_inlineBodyFetched, onCopy},
    {HOOK_inlineExpanded, onExpanded},
};

static void relative(Byte *at, Byte opcode, const Byte *to)
{
    at[0] = opcode;
    *(long *)(at + 1) = (long)(to - (at + 5));
}

/* place: jmp stub.  stub: save, handler(registers), restore, the instructions that stood at the place, jmp back. */
static int install(const Hook *hook)
{
    static const Byte save[] = {0x9c, 0x60, 0x54}, restore[] = {0x83, 0xc4, 0x04, 0x61, 0x9d};
    Byte *place = real + hook->rva, *stub, *at;
    Dword old;
    int i;
    for (i = 0; i < hook->size; ++i)
        if (hook->mask[i] && place[i] != (Byte)hook->bytes[i])
            return fail("other bytes at", hook->name);
    at = stub = (Byte *)VirtualAlloc(0, 64, MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    if (!stub || !VirtualProtect(place, hook->size, PAGE_EXECUTE_READWRITE, &old))
        return fail("no memory for", hook->name);
    memcpy(at, save, sizeof save), at += sizeof save;
    relative(at, 0xe8, (const Byte *)hook->handler), at += 5;
    memcpy(at, restore, sizeof restore), at += sizeof restore;
    memcpy(at, place, hook->size), at += hook->size;
    relative(at, 0xe9, place + hook->size);
    relative(place, 0xe9, stub);
    return 0;
}

/* ---- the two functions of a pass ----------------------------------------------------------------------------- */

static int copyStreams(const char *variable, int argc, char **argv, int save)
{
    static const char *const ends[] = {"in", "gl", "sy", "ex"};
    char ours[MAX_PATH], theirs[MAX_PATH], prefix[MAX_PATH];
    int i, k;
    if (!GetEnvironmentVariableA(variable, prefix, sizeof prefix - 2))
        return 0;
    for (i = 1; i + 1 < argc && strcmp(argv[i], "-il"); ++i)
        ;
    if (i + 1 >= argc)
        return fail("no option -il for", variable);
    for (k = 0; k < 4; ++k) {
        sprintf(ours, "%s%s", prefix, ends[k]);
        sprintf(theirs, "%s%s", argv[i + 1], ends[k]);
        if (save ? !CopyFileA(theirs, ours, FALSE) : !DeleteFileA(theirs) || !CopyFileA(ours, theirs, TRUE))
            return fail("cannot copy", save ? theirs : ours);
    }
    return 0;
}

static int load(void)
{
    char path[MAX_PATH];
    HMODULE self = GetModuleHandleA("C2.DLL");
    if (real) return 0;
    if (!self || !GetModuleFileNameA(self, path, sizeof path - 8) || !strrchr(path, '\\'))
        return fail("cannot find", "C2.DLL");
    strcpy(strrchr(path, '\\') + 1, "C2_real.dll");
    real = (Byte *)LoadLibraryA(path);
    return real ? 0 : fail("cannot load", path);
}

int __stdcall InvokeCompilerPass(int argc, char **argv, int last)
{
    char name[MAX_PATH];
    int i, k, code;
    if (load() || copyStreams("VC6_SAVE", argc, argv, 1) || copyStreams("VC6_FEED", argc, argv, 0))
        return 2;
    if (GetEnvironmentVariableA("VC6_BREAK", name, sizeof name)) {
        for (i = k = 0; i < argc; ++i)
            if (strcmp(argv[i], "-Gy")) argv[k++] = argv[i];
        if (k == argc) return fail("no option", "-Gy"), 2;
        argc = k;
    }
    if (GetEnvironmentVariableA("VC6_TRACE", name, sizeof name)) {
        trace = fopen(name, "w");
        if (!trace) return fail("cannot write", name), 2;
        for (i = 0; i < sizeof hooks / sizeof *hooks; ++i)
            if (install(&hooks[i])) return 2;
    }
    code = ((Invoke)GetProcAddress((HMODULE)real, "_InvokeCompilerPass@12"))(argc, argv, last);
    if (trace) {
        fprintf(trace, "end\n");
        fclose(trace);
    }
    return code;
}

int __stdcall AbortCompilerPass(int code)
{
    return load() ? 0 : ((Abort)GetProcAddress((HMODULE)real, "_AbortCompilerPass@4"))(code);
}
