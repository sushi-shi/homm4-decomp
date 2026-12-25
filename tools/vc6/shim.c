/* The C2.DLL of a copied toolchain. CL loads it as the second pass; it loads the real one, C2_real.dll beside it,
 * and forwards both of its functions. What else it does is said in the environment, file names without a folder:
 *
 *   VC6_SAVE=il       copy what the first pass wrote to ilin, ilgl, ilsy and ilex
 *   VC6_FEED=il       put such copies in place of what the first pass wrote
 *   VC6_TRACE=file    write what the inline pass does, a line for each event (homm4.vc6.trace reads it)
 *   VC6_FLOW=file     the same for the passes over jumps (homm4.vc6.flow reads it)
 *   VC6_REGISTERS=file   and for registers and places in the frame (homm4.vc6.allocation reads it)
 *   VC6_RANKS=file    each rank of an operand, and each comparison of two that a hash decides (homm4.vc6.symbols reads it)
 *   VC6_MORE=number   with VC6_RANKS: the hashes are those of a unit with so many more symbols in front
 *   VC6_OTHER=name    with VC6_FLOW: this function finds the other kind of frame left by the function before it
 *   VC6_FORCE=file    take some decisions differently: a line for each, `NAME KIND NUMBER NUMBER`, parted by tabs. The
 *                     kinds stand in front of the functions below that begin with `force`. A decision has the number of its
 *                     event in the function, from 0, as the traces count them
 *   VC6_BREAK=1       leave out an option: the object must then differ
 *
 * With VC6_FEED the first pass does not run: a copy of this DLL stands in its place and does nothing.
 *
 * places.h is made by homm4.vc6.shim from the table of places: this file holds no address. A hook goes in only
 * where the expected bytes stand.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "places.h"

typedef int (__stdcall *Invoke)(int, char **, int);
typedef int (__stdcall *Abort)(int);
typedef unsigned char Byte;
typedef unsigned long Dword;

static Byte *real;
static FILE *trace, *flow, *registers, *ranks;
static Dword more;

#define DWORD_AT(base, offset) (*(Dword *)((Byte *)(base) + (offset)))
#define SHORT_AT(base, offset) (*(short *)((Byte *)(base) + (offset)))

static int fail(const char *what, const char *which)
{
    printf("shim: %s %s\n", what, which);
    fflush(stdout);
    return 1;
}

/* ---- the events of the inline pass --------------------------------------------------------------------------- */

/* The registers as `pushfd; pushad` leave them, where the code goes on, and the stack above. */
typedef struct { Dword edi, esi, ebp, esp, ebx, edx, ecx, eax, flags, resume, stack[1]; } Registers;

#define STACK(r, offset) ((r)->stack[(offset) / 4])

/* A function symbol: name, cost, two words of flags. The record of a function of another unit ends before the cost. */
static void symbol(const Byte *s)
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

/* ---- the events of the passes over jumps ---------------------------------------------------------------------- */

#define NEXT(tuple) (*(Byte **)(tuple))
#define PREVIOUS(tuple) (*(Byte **)((tuple) + 0x0c))
#define IS_CODE(tuple) ((tuple)[9] & 1)

/* A tuple: address, kind, opcode, condition of a jump. */
static void tuple(const Byte *t)
{
    fprintf(flow, "\t%lx %x %lx %lx", (Dword)t, t[8], DWORD_AT(t, 4), t[8] == 0x11 ? DWORD_AT(t, 0x20) : 0);
}

/* Bytes of each instruction between two tuples, in a frame by EBP, in one by ESP, or as the compiler takes them now. */
static void sizes(const Byte *first, const Byte *last, Dword byEsp, Dword slots)
{
    Dword *frame = (Dword *)(real + PLACE_frameByEsp), *slot = (Dword *)(real + PLACE_slotsByEsp);
    Dword frameNow = *frame, slotNow = *slot;
    *frame = byEsp, *slot = slots;
    fprintf(flow, "\t");
    for (; ; first = NEXT(first)) {
        if (IS_CODE(first))
            fprintf(flow, "%d ", ((int (__fastcall *)(const Byte *))(real + PLACE_instructionSize))(first));
        if (first == last) break;
    }
    *frame = frameNow, *slot = slotNow;
}

static void allSizes(const Byte *first, const Byte *last)
{
    sizes(first, last, DWORD_AT(real, PLACE_frameByEsp), DWORD_AT(real, PLACE_slotsByEsp));
    sizes(first, last, 0, 0);
    sizes(first, last, 1, 1);
}

static void __cdecl onFlow(Registers *r)
{
    static int exchanged;
    char other[4096];
    if (!exchanged && GetEnvironmentVariableA("VC6_OTHER", other, sizeof other)
        && !strcmp(other, *(char **)(*(Byte **)r->ecx + 0x18))) {
        exchanged = 1;
        DWORD_AT(real, PLACE_frameByEsp) = DWORD_AT(real, PLACE_slotsByEsp) = !DWORD_AT(real, PLACE_frameByEsp);
    }
    fprintf(flow, "function\t%lu\t%lu\t%d\t%s\n", DWORD_AT(real, PLACE_frameByEsp), DWORD_AT(real, PLACE_slotsByEsp),
            DWORD_AT(real, PLACE_optionFast) != 0, *(char **)(*(Byte **)r->ecx + 0x18));
}

static void __cdecl onFrame(Registers *r)
{
    fprintf(flow, "frame\t%lx\t%s\n", DWORD_AT(r->esi, 0x34), *(char **)(*(Byte **)r->esi + 0x18));
}

static void references(const Byte *label)
{
    const Byte *reference = *(Byte **)(label + 0x1c);
    for (; reference; reference = NEXT(reference))
        tuple(*(Byte **)(reference + 0x0c));
    fprintf(flow, "\n");
}

static void __cdecl onJumps(Registers *r)
{
    fprintf(flow, "jumps\t%lx", r->ecx);
    references((Byte *)r->ecx);
}

static void __cdecl onPair(Registers *r)
{
    const Byte *a = (Byte *)r->ebp, *b = (Byte *)r->ebx;
    fprintf(flow, "pair\t%lx\t%lx\t%lu\t%u\t%u\t%u\t%u\t%lx", (Dword)a, (Dword)b, STACK(r, 0x18), SHORT_AT(a, 0x10) & 0xffff,
            SHORT_AT(b, 0x10) & 0xffff, SHORT_AT(a, 0x12) & 0xffff, SHORT_AT(b, 0x12) & 0xffff, STACK(r, 0x28));
    tuple((Byte *)r->esi);
    tuple((Byte *)r->edi);
    allSizes(NEXT(r->esi), a);
    fprintf(flow, "\n");
}

static void __cdecl onJoined(Registers *r)
{
    const Byte *t;
    fprintf(flow, "joined\t%lx\t%lx\t%lx\t", r->ebp, r->ebx, r->esi);
    for (t = NEXT(r->esi); t != (Byte *)r->ebp; t = NEXT(t))
        if (t[8] == 0x11) fprintf(flow, "%lx ", (Dword)t);
    fprintf(flow, "\n");
}

static void __cdecl onUnentered(Registers *r)
{
    const Byte *before = PREVIOUS(r->ecx);
    while (before && !IS_CODE(before))
        before = PREVIOUS(before);
    fprintf(flow, "front\t%lx", r->ecx);
    if (before) tuple(before); else fprintf(flow, "\t0 0 0 0");
    references((Byte *)r->ecx);
}

static void __cdecl onUnenteredPair(Registers *r)
{
    fprintf(flow, "both\t%lx\t%lx\t%lu\t%u\t%u\n", r->ebp, r->ebx, STACK(r, 0x14), SHORT_AT(r->ebp, 0x10) & 0xffff,
            SHORT_AT(r->ebx, 0x10) & 0xffff);
}

static void __cdecl onPutInFront(Registers *r)
{
    fprintf(flow, "placed\n");
}

static void __cdecl onFall(Registers *r)
{
    fprintf(flow, "fall\t%lx\t%lu\t%u\n", r->ebp, STACK(r, 0x10), SHORT_AT(r->ebp, 0x10) & 0xffff);
}

static void __cdecl onFallJoined(Registers *r)
{
    fprintf(flow, "landed\t%lx\n", r->ebp);
}

/* The jump, what stands in front of the block that it goes to, the kinds of the block's tuples, their sizes. */
static void exitBlock(const Byte *jump, const Byte *label, const Byte *last)
{
    const Byte *before = PREVIOUS(label), *t, *target;
    while (before && !IS_CODE(before) && before[8] != 0x1a)
        before = before[8] == 0x19 ? 0 : PREVIOUS(before);
    target = before && before[8] == 0x11 ? *(Byte **)(before + 0x18) : 0;
    fprintf(flow, "exit\t%lx\t%u\t%d", (Dword)jump, SHORT_AT(jump, 0x10) & 0xffff,
            target && target[8] == 4 && *(Byte **)(*(Byte **)(target + 0x14) + 0x32) == label);
    if (before) tuple(before); else fprintf(flow, "\t0 0 0 0");
    fprintf(flow, "\t");
    for (t = NEXT(label); ; t = NEXT(t)) {
        fprintf(flow, "%x ", t[8]);
        if (t == last) break;
    }
    allSizes(NEXT(label), last);
    fprintf(flow, "\n");
}

static void __cdecl onExitTest(Registers *r)
{
    exitBlock((Byte *)STACK(r, 0x14), (Byte *)r->ebx, (Byte *)r->edi);
}

static void __cdecl onExitMoved(Registers *r)
{
    exitBlock((Byte *)r->esi, (Byte *)r->ebx, (Byte *)r->edi);
    fprintf(flow, "moved\n");
}

static void __cdecl onExitCopied(Registers *r)
{
    fprintf(flow, "copied\n");
}

/* ---- the events of the register allocator --------------------------------------------------------------------- */

#define RECORD_HANDLE(r) DWORD_AT(r, 0x1c)
#define CALL 0x184                              /* opcode */

/* A set: chunks of first member, next chunk, 32 bits. */
static void members(const Byte *set)
{
    const Byte *chunk;
    int bit;
    for (chunk = set ? *(Byte **)set : 0; chunk; chunk = *(Byte **)(chunk + 4))
        for (bit = 0; bit < 32; ++bit)
            if (DWORD_AT(chunk, 8) & (1UL << bit))
                fprintf(registers, "%lu ", DWORD_AT(chunk, 0) + bit);
}

static const Byte *record(Dword handle)
{
    const Byte *found = *(Byte **)(real + PLACE_liveRangeTable + (handle & 0x3ff) * 4);
    while (found && RECORD_HANDLE(found) != handle)
        found = *(Byte **)(found + 0x2c);
    return found;
}

/* A symbol: address, kind, name. The kinds: 3 a value without a name, 4 a local, 5 a parameter, 13 a constant, with its
 * number or the name of what it is the address of. */
static void variable(const Byte *symbol)
{
    const char *name = 0;
    const Byte *operand;
    fprintf(registers, "\t%lx\t%u\t", (Dword)symbol, symbol[4]);
    if (symbol[4] == 13) {
        operand = *(Byte **)(symbol + 0x28);
        if (operand[8] == 7) {
            fprintf(registers, "%ld", DWORD_AT(operand, 0x18));
            return;
        }
        symbol = operand[8] == 3 ? *(Byte **)(*(Byte **)(operand + 0x14) + 8) : 0;
    } else if (symbol[4] != 4 && symbol[4] != 5)
        symbol = 0;
    if (symbol && *(Byte **)symbol)
        name = *(char **)(*(Byte **)symbol + 0x18);
    fprintf(registers, "%s", name && !IsBadStringPtrA(name, 64) ? name : "");
}

/* A group: handle, weight, the registers it may have, those it prefers. */
static void group(const Byte *g)
{
    const Byte *preference;
    fprintf(registers, "\t%lu\t%ld\t", RECORD_HANDLE(g), DWORD_AT(g, 0x3c));
    members(*(Byte **)(g + 0x20));
    fprintf(registers, "\t");
    for (preference = *(Byte **)(g + 0x34); preference; preference = NEXT(preference))
        fprintf(registers, "%lu:%ld ", DWORD_AT(*(Byte **)(preference + 4), 0x1c), DWORD_AT(preference, 8));
}

/* The function at hand, before its first event. */
static void here(void)
{
    static const Byte *last;
    const Byte *body = *(Byte **)(real + PLACE_currentFunctionBody);
    if (body == last) return;
    last = body;
    fprintf(registers, "function\t%d\t%s\n", DWORD_AT(real, PLACE_optionFast) != 0, *(char **)(*(Byte **)body + 0x18));
}

/* The group EAX lives in the block EBP: priority so far, factor of the block, references or -1 for none,
 * line of the block. */
static void __cdecl onBlock(Registers *r)
{
    const Byte *tuple = *(Byte **)(r->ebp + 0x1c), *last = *(Byte **)(r->ebp + 0x20);
    here();
    while (tuple && tuple != last && !SHORT_AT(tuple, 0x10)) tuple = *(Byte **)tuple;
    fprintf(registers, "block\t%lu\t%ld\t%ld\t%ld\t%u\n", RECORD_HANDLE(r->eax), DWORD_AT(r->eax, 0x0c), r->esi,
            ((Byte *)r->eax)[6] & 0x10 ? DWORD_AT(r->eax, 0x18) : -1, tuple ? SHORT_AT(tuple, 0x10) & 0xffff : 0);
}

/* A group loses the byte registers, because of a tuple at a line. */
static void kept(Dword group_, Dword tuple)
{
    fprintf(registers, "kept\t%lu\t%u\n", RECORD_HANDLE(group_), SHORT_AT(tuple, 0x10) & 0xffff);
}

static void __cdecl onByteKept(Registers *r)
{
    kept(STACK(r, 0x30), STACK(r, 0x2c));
}

static void __cdecl onByteLeft(Registers *r)
{
    kept(r->esi, r->ebp);
}

static void __cdecl onNextGroup(Registers *r)
{
    const Byte *g = (Byte *)r->ecx;
    here();
    fprintf(registers, "next\t%lu\t%ld\t%lu\t%ld\t%x\n", RECORD_HANDLE(g), DWORD_AT(g, 0x0c), DWORD_AT(g, 0x40),
            DWORD_AT(g, 0x3c), g[5]);
}

static void __cdecl onChoice(Registers *r)
{
    const Byte *g = (Byte *)r->ecx, *chunk, *neighbour;
    int bit;
    fprintf(registers, "group\t%lu\t%ld\t%lu\t%lu", r->edx, DWORD_AT(g, 0x0c), DWORD_AT(g, 0x40), DWORD_AT(g, 0x24));
    group(g);
    variable(*(Byte **)g);
    fprintf(registers, "\n");
    for (chunk = *(Byte **)STACK(r, 4); chunk; chunk = *(Byte **)(chunk + 4))
        for (bit = 0; bit < 32; ++bit)
            if (DWORD_AT(chunk, 8) & (1UL << bit)) {
                neighbour = record(DWORD_AT(chunk, 0) + bit);
                fprintf(registers, "near");
                group(neighbour);
                fprintf(registers, "\n");
            }
}

static void __cdecl onChosen(Registers *r)
{
    int i;
    fprintf(registers, "chosen\t%lu\t%lu\t", RECORD_HANDLE(r->ebx), r->edi);
    for (i = 0; i < 9; ++i)
        fprintf(registers, "%ld ", DWORD_AT(real, PLACE_registerCosts + 4 * i));
    fprintf(registers, "\n");
}

/* EBP is not in the order while the frame is addressed by it. */
static int isInOrder(int one)
{
    const Byte *at = real + PLACE_registerPreferenceOrder;
    while (DWORD_AT(at, 0) && DWORD_AT(at, 0) != (Dword)one) at += 4;
    return DWORD_AT(at, 0) != 0;
}

static void __cdecl onRequest(Registers *r)
{
    const Byte *wanted = *(Byte **)(r->edi + 0x2c);
    int i;
    here();
    fprintf(registers, "request\t%lx\t%lu\t%lu\t%ld\t", DWORD_AT(STACK(r, 0x20), 0x14), RECORD_HANDLE(r->edi), wanted ? RECORD_HANDLE(wanted) : 0,
            (DWORD_AT(real, PLACE_scratchCursor) - (Dword)(real + PLACE_registerPreferenceOrder)) / 4);
    for (i = 1; i < 9; ++i)
        if (DWORD_AT(real, PLACE_registerBindings + 4 * i)) fprintf(registers, "%d ", i);
    fprintf(registers, "\t");
    for (i = 1; i < 9; ++i)
        if (!isInOrder(i) || ((int (__fastcall *)(const Byte *, Dword))(real + PLACE_setHas))(
                *(Byte **)(real + PLACE_registerConflictSets + 4 * i), RECORD_HANDLE(r->edi)))
            fprintf(registers, "%d ", i);
    fprintf(registers, "\n");
}

static void __cdecl onBound(Registers *r)
{
    fprintf(registers, "bound\t%lu\t%lu\n", RECORD_HANDLE(r->edx), r->esi);
}

/* A register is looked for: for a byte or not, place of the last one found, places to look at, registers of the order
 * that the function has used so far, registers in use here. */
static void __cdecl onFree(Registers *r)
{
    int i;
    here();
    fprintf(registers, "free\t%lu\t%lu\t%lu\t", r->edx, DWORD_AT(real, PLACE_freeRegisterCursor), DWORD_AT(real, PLACE_freeRegisterCount));
    for (i = 1; i < 9; ++i)
        if (real[PLACE_registerDescriptors + i * 0x54 + 5] & 0x10) fprintf(registers, "%d ", i);
    fprintf(registers, "\t");
    members((Byte *)r->ecx);
    fprintf(registers, "\n");
}

/* A value of memory has a register of its own: the register, the symbol of the value. */
static void takenOut(const Byte *operand_)
{
    fprintf(registers, "split\t%lu\t%lx\n", RECORD_HANDLE(*(Byte **)(*(Byte **)(operand_ + 0x18) + 8)), DWORD_AT(operand_, 0x14));
}

static void __cdecl onLoadTaken(Registers *r)
{
    takenOut((Byte *)r->ebp);
}

static void __cdecl onStoreTaken(Registers *r)
{
    takenOut((Byte *)r->ebx);
}

static void __cdecl onStackValues(Registers *r)
{
    const Byte *value;
    Dword index;
    here();
    for (value = *(Byte **)(real + PLACE_stackSymbolList); value; value = *(Byte **)(value + 0x2c)) {
        index = DWORD_AT(value, 0x38);
        fprintf(registers, "value\t%lu\t%x\t%lu\t%lu\t", index, value[6], DWORD_AT(value, 0x20), DWORD_AT(value, 0x34));
        members(*(Byte **)(*(Byte **)(real + PLACE_stackInterference) + 4 * index));
        variable(value);
        fprintf(registers, "\n");
    }
}

static void __cdecl onBins(Registers *r)
{
    const Byte *bin = *(Byte **)(real + PLACE_stackBins);
    Dword i;
    fprintf(registers, "bins\t%lx\t%lu\t%lu\n", DWORD_AT(STACK(r, 0x20), 0x34), DWORD_AT(real, PLACE_fixedStackBins),
            STACK(r, 0x10));
    for (i = 0; i < DWORD_AT(real, PLACE_stackBinCount); ++i, bin += 20) {
        fprintf(registers, "bin\t%lu\t%ld\t", DWORD_AT(bin, 8), DWORD_AT(bin, 12));
        members(*(Byte **)bin);
        fprintf(registers, "\n");
    }
}

/* An operand of a written instruction: D or S for one that it sets or reads, B and I for base and index of an address.
 * `r` a register: its number and the symbol of the value in it, 0 when the instruction or a call wants this register.
 * `s` a value on the stack: its place in the frame and its symbol. */
static void operand(const Byte *o, char side)
{
    const Byte *symbol = 0, *of;
    if (o[8] == 1) {
        symbol = *(Byte **)(o + 0x18);
        of = *(Byte **)(o + 0x14);
        if (symbol[4] == 1 && RECORD_HANDLE(*(Byte **)(symbol + 8)) < 9)
            fprintf(registers, "\t%c r %lu %lx", side, RECORD_HANDLE(*(Byte **)(symbol + 8)), of && of[4] != 1 ? (Dword)of : 0);
        return;
    }
    if (o[8] == 2 || o[8] == 3)
        symbol = *(Byte **)(o + 0x14);
    else if (o[8] == 5 || o[8] == 6) {
        if (*(Byte **)(o + 0x28)) operand(*(Byte **)(o + 0x28), 'B');
        if (*(Byte **)(o + 0x2c)) operand(*(Byte **)(o + 0x2c), 'I');
        symbol = *(Byte **)(o + 0x20);
    }
    if (symbol) symbol = *(Byte **)(symbol + 8);
    if (symbol && symbol[4] >= 3 && symbol[4] <= 5)
        fprintf(registers, "\t%c s %ld %lx", side, symbol[4] == 3 ? DWORD_AT(symbol, 0x28) : DWORD_AT(*(Byte **)symbol, 0x0c),
                (Dword)symbol);
}

static void operands(const Byte *list, char side)
{
    for (; list; list = NEXT(list))
        operand(list, side);
}

static void __cdecl onInstruction(Registers *r)
{
    const Byte *t = (Byte *)r->ebx;
    here();
    fprintf(registers, "code\t%lu\t%u\t%lx", r->ebp - DWORD_AT(r->esi, 0x0c), SHORT_AT(t, 0x10) & 0xffff, DWORD_AT(t, 4));
    operands(*(Byte **)(t + 0x18), 'S');
    operands(*(Byte **)(t + 0x1c), 'D');
    fprintf(registers, "\n");
}

/* An operand of an expression: its rank, what it is, the number of its symbol, a name. `v` is a variable or parameter,
 * `a` the address of one, `c` the result of a call, with the function, `e` the value of an expression that the function
 * uses again, `l` a load through such a value, `-` something else. */
static void ranked(const Byte *t)
{
    const Byte *symbol = t[8] >= 1 && t[8] <= 3 ? *(Byte **)(t + 0x14) : 0, *made;
    const Byte *base = (t[8] == 5 || t[8] == 6) && !DWORD_AT(t, 0x2c) ? *(Byte **)(t + 0x28) : t;
    const char *name;
    char what = '-';
    if (symbol && (symbol[4] == 4 || symbol[4] == 5))
        what = t[8] == 3 ? 'a' : 'v';
    else if (symbol && symbol[4] == 3 && (made = *(Byte **)(symbol + 0x14)) != 0 && !IsBadReadPtr(made, 0x1c)
             && (SHORT_AT(made, 4) & 0xffff) == CALL && (made = *(Byte **)(made + 0x18)) != 0 && !IsBadReadPtr(made, 0x18)
             && made[8] == 4 && !IsBadReadPtr(*(Byte **)(made + 0x14), 0x2c)) {
        symbol = *(Byte **)(made + 0x14);
        what = 'c';
    }
    else if (base && (base[8] == 1 || base[8] == 2) && (made = *(Byte **)(base + 0x14))[4] == 3 && !DWORD_AT(made, 0x14)) {
        symbol = made;
        what = base == t ? 'e' : 'l';
    }
    name = what == 'c' ? *(char **)(symbol + 0x18) : (what == 'v' || what == 'a') && *(Byte **)symbol ? *(char **)(*(Byte **)symbol + 0x18) : 0;
    fprintf(registers, "\t%lx\t%c\t%lu\t%s", DWORD_AT(t, 0x0c), what,
            what == '-' ? 0 : DWORD_AT(symbol, what == 'c' ? 0x28 : 0x1c), name ? name : "");
}

/* The step EBX of an expression is made. Of two operands the one with the larger rank is evaluated first. */
static void __cdecl onOperands(Registers *r)
{
    const Byte *t = (Byte *)r->ebx, *first = *(Byte **)(t + 0x18);
    if (!first || !NEXT(first) || NEXT(NEXT(first))) return;
    here();
    fprintf(registers, "pair\t%u\t%x", SHORT_AT(t, 0x10) & 0xffff, SHORT_AT(t, 4) & 0xffff);
    ranked(first);
    ranked(NEXT(first));
    fprintf(registers, "\n");
}

/* ---- the events of the ranks ----------------------------------------------------------------------------------- */

/* Where the rank of an operand comes from: the tuple that makes its value, or the value that it is reached by. */
static const Byte *ranking(const Byte *t)
{
    const Byte *symbol, *base;
    if (t[8] == 1 || t[8] == 2) {
        symbol = *(Byte **)(t + 0x14);
        if (*(Byte **)(symbol + 0x14)) return *(Byte **)(symbol + 0x14);
    }
    if ((t[8] == 5 || t[8] == 6) && !DWORD_AT(t, 0x2c) && (base = *(Byte **)(t + 0x28)) != 0 && (base[8] == 1 || base[8] == 2)) {
        symbol = *(Byte **)(base + 0x14);
        if (*(Byte **)(symbol + 0x14)) return *(Byte **)(symbol + 0x14);
    }
    return t;
}

#define FIRST_DECLARED 300                      /* functions with a smaller number are known to the compiler */

/* The function at hand, before its first event. */
static void rankedIn(void)
{
    static const Byte *last;
    const Byte *body = *(Byte **)(real + PLACE_currentFunctionBody);
    if (body == last) return;
    last = body;
    fprintf(ranks, "function\t%s\n", *(char **)(*(Byte **)body + 0x18));
}

static void __cdecl onLeafRanked(Registers *r)
{
    const Byte *t = (Byte *)r->ebp, *base;
    Dword number;
    rankedIn();
    if (more && t[8] == 4 && (number = DWORD_AT(*(Byte **)(t + 0x14), 0x28)) >= FIRST_DECLARED) {
        number += more;
        r->eax = (number & 0xffff) ^ (number >> 16);
    }
    fprintf(ranks, "leaf\t%lx\t%lx\t%d", (Dword)t, r->eax & 0xffff, t[8]);
    if (t[8] <= 4)
        fprintf(ranks, "\t%d\t%lu", (*(Byte **)(t + 0x14))[4], DWORD_AT(*(Byte **)(t + 0x14), t[8] == 4 ? 0x28 : 0x1c));
    else if (t[8] <= 6 && (base = *(Byte **)(t + 0x28)) != 0)
        fprintf(ranks, "\t%lx\t%d\t%d\t%lu", (Dword)ranking(base), base[8], base[8] <= 4 ? (*(Byte **)(base + 0x14))[4] : 0,
                base[8] <= 4 ? DWORD_AT(*(Byte **)(base + 0x14), base[8] == 4 ? 0x28 : 0x1c) : 0);
    fprintf(ranks, "\n");
}

static void __cdecl onExpressionRanked(Registers *r)
{
    const Byte *t = (Byte *)r->ebp, *operand;
    rankedIn();
    fprintf(ranks, "expression\t%lx\t%lx\t%x", (Dword)t, r->eax & 0xffff, SHORT_AT(t, 4) & 0xffff);
    for (operand = *(Byte **)(t + 0x18); operand; operand = NEXT(operand))
        fprintf(ranks, "\t%lx %lx", (Dword)ranking(operand), DWORD_AT(operand, 0x0c));
    fprintf(ranks, "\n");
}

static void __cdecl onCompared(Registers *r)
{
    const Byte *first = (Byte *)r->ecx, *second = (Byte *)r->edx;
    Dword one = DWORD_AT(first, 0x0c), other = DWORD_AT(second, 0x0c);
    rankedIn();
    if (one >> 16 == other >> 16)
        fprintf(ranks, "compare\t%lx %lx\t%lx %lx\n", (Dword)ranking(first), one, (Dword)ranking(second), other);
}

/* ---- decisions taken differently ------------------------------------------------------------------------------ */

typedef struct { char name[4096], kind[16]; long a, b; } Force;

#define FORCES 4096
#define HERE 256                                /* of one function */

static Force *forces;
static int forceCount, hereCount;
static const Force *forcedHere[HERE];
static const char *forcedFunction;
static int budgets, choices, requests, looks, ends, falls, exits, sitesSeen;

static int readForces(void)
{
    char name[MAX_PATH], line[8192], *field;
    FILE *file;
    if (!GetEnvironmentVariableA("VC6_FORCE", name, sizeof name))
        return 0;
    file = fopen(name, "r");
    forces = (Force *)calloc(FORCES, sizeof *forces);
    if (!file || !forces) return fail("cannot read", name);
    while (forceCount < FORCES && fgets(line, sizeof line, file)) {
        Force *one = &forces[forceCount++];
        field = strtok(line, "\t\n");
        if (!field || strlen(field) >= sizeof one->name) return fail("no function in", name);
        strcpy(one->name, field);
        field = strtok(0, "\t\n");
        if (!field || strlen(field) >= sizeof one->kind) return fail("no kind in", name);
        strcpy(one->kind, field);
        field = strtok(0, "\t\n"), one->a = field ? strtol(field, 0, 0) : 0;
        field = strtok(0, "\t\n"), one->b = field ? strtol(field, 0, 0) : 0;
    }
    fclose(file);
    return 0;
}

/* The function at hand: what is to be done differently in it, and all counts from 0. */
static void enter(const char *name)
{
    int i;
    if (name == forcedFunction) return;
    forcedFunction = name;
    hereCount = budgets = choices = requests = looks = ends = falls = exits = sitesSeen = 0;
    for (i = 0; i < forceCount && hereCount < HERE; ++i)
        if (!strcmp(forces[i].name, name)) forcedHere[hereCount++] = &forces[i];
}

static void enterBody(void)
{
    enter(*(char **)(**(Byte ***)(real + PLACE_currentFunctionBody) + 0x18));
}

static const Force *due(const char *kind, long a)
{
    int i;
    for (i = hereCount - 1; i >= 0; --i)        /* the last one counts */
        if (forcedHere[i]->a == a && !strcmp(forcedHere[i]->kind, kind)) return forcedHere[i];
    return 0;
}

/* only: the functions with such a line are compiled, in the order of the lines, and no others. Those lines stand first. */
static void __cdecl forceNext(Registers *r)
{
    static int at;
    Byte *first = *(Byte **)(real + PLACE_functionsLeft), *symbol_, *found = 0;
    if (strcmp(forces[0].kind, "only")) return;
    for (; at < forceCount && !strcmp(forces[at].kind, "only") && !found; ++at)
        for (symbol_ = first; symbol_ && !found; symbol_ = *(Byte **)(symbol_ + 0x6f))
            if (!strcmp(*(char **)(symbol_ + 0x18), forces[at].name)) found = symbol_;
    for (symbol_ = first; symbol_; symbol_ = *(Byte **)(symbol_ + 0x6f))
        symbol_[0x73] = (Byte)(symbol_ == found ? symbol_[0x73] | 0x20 : symbol_[0x73] & ~0x20);
}

/* cost N: the function counts as N tuples longer for its own budget. */
static void __cdecl forceCost(Registers *r)
{
    static Byte *changed;
    static short before;
    Byte *symbol_ = *(Byte **)r->esi;
    int i;
    if (changed) SHORT_AT(changed, 0x6d) = before, changed = 0;
    enter(*(char **)(symbol_ + 0x18));
    for (i = 0; i < hereCount; ++i)
        if (!strcmp(forcedHere[i]->kind, "cost")) {
            changed = symbol_, before = SHORT_AT(symbol_, 0x6d);
            SHORT_AT(symbol_, 0x6d) = (short)(before + forcedHere[i]->a);
        }
}

static void __cdecl forceSite(Registers *r)
{
    ++sitesSeen;
}

/* site I 1|0: the call I, of those that reach the tests, becomes a copy or stays, whatever the budget says. */
static void __cdecl forceBudget(Registers *r)
{
    const Force *one = due("site", sitesSeen - 1);
    if (!one) return;
    r->eax = (r->eax & 0xffff0000) | (DWORD_AT(r->edi, 0x6d) & 0xffff);
    r->esi = STACK(r, 0x48);
    r->resume = (Dword)(real + (one->b ? PLACE_inlineBudgetPassed : PLACE_inlineRefused));
}

/* phase: what the first function of a unit finds, another one finds too, and the other way round. */
static int phase;

static void __cdecl forcePhase(Registers *r)
{
    enterBody();
    if (due("phase", 0) && !phase) {
        phase = 1;
        DWORD_AT(real, PLACE_globalOptPhaseFlag) = !DWORD_AT(real, PLACE_globalOptPhaseFlag);
    }
}

/* operands A B: of two operands with the ranks A and B the hashes change places. */
static void exchangeHashes(Byte *first, Byte *second)
{
    static struct { const Byte *operand; Dword rank; } done[2 * HERE];
    static int count;
    Dword one = DWORD_AT(first, 0x0c), other = DWORD_AT(second, 0x0c);
    int i;
    for (i = 0; i < hereCount; ++i)
        if (!strcmp(forcedHere[i]->kind, "operands") && (((Dword)forcedHere[i]->a == one && (Dword)forcedHere[i]->b == other)
                                                         || ((Dword)forcedHere[i]->a == other && (Dword)forcedHere[i]->b == one)))
            break;
    if (i == hereCount) return;
    for (i = 0; i < 2 * HERE; ++i)
        if ((done[i].operand == first && done[i].rank == one) || (done[i].operand == second && done[i].rank == other)) return;
    count = (count + 2) % (2 * HERE - 2);
    done[count].operand = first, done[count].rank = DWORD_AT(first, 0x0c) = other;
    done[count + 1].operand = second, done[count + 1].rank = DWORD_AT(second, 0x0c) = one;
}

static void __cdecl forceCompared(Registers *r)
{
    enterBody();
    if (hereCount) exchangeHashes((Byte *)r->ecx, (Byte *)r->edx);
}

static void __cdecl forceEvaluated(Registers *r)
{
    Byte *first = *(Byte **)(r->ebx + 0x18);
    enterBody();
    if (hereCount && first && NEXT(first) && !NEXT(NEXT(first))) exchangeHashes(first, NEXT(first));
}

/* symbols N: the addresses of variables are met as if N more variables stood in front of them. */
static void __cdecl forceBucket(Registers *r)
{
    int i;
    enterBody();
    for (i = 0; i < hereCount; ++i)
        if (!strcmp(forcedHere[i]->kind, "symbols") && (*(Byte **)(r->ebp - 0x10))[8] != 7)
            DWORD_AT(r->ebp, -8) = (DWORD_AT(r->ebp, -8) + forcedHere[i]->a) & 0x3f;
}

/* priority GROUP P, place GROUP P: the priority of a group, and the place of its last definition. */
static void __cdecl forcePriority(Registers *r)
{
    int i;
    Byte *group_;
    enterBody();
    for (i = 0; i < hereCount; ++i)
        if (!strcmp(forcedHere[i]->kind, "priority") && (group_ = (Byte *)record(forcedHere[i]->a)) != 0)
            DWORD_AT(group_, 0x0c) = forcedHere[i]->b;
        else if (!strcmp(forcedHere[i]->kind, "place") && (group_ = (Byte *)record(forcedHere[i]->a)) != 0)
            DWORD_AT(group_, 0x40) = forcedHere[i]->b;
}

/* The same for a group that a cut made: it stands in the list of those that wait already, and moves there. */
static void moveForced(void)
{
    int i;
    Byte **first = (Byte **)(real + PLACE_waitingGroups), *group_, *before, *behind;
    for (i = 0; i < hereCount; ++i) {
        if (strcmp(forcedHere[i]->kind, "priority") || !(group_ = (Byte *)record(forcedHere[i]->a))) continue;
        for (behind = *first; behind && behind != group_; behind = *(Byte **)(behind + 0x14)) ;
        if (!behind || (long)DWORD_AT(group_, 0x0c) == forcedHere[i]->b) continue;
        before = *(Byte **)(group_ + 0x18);
        behind = *(Byte **)(group_ + 0x14);
        if (before) *(Byte **)(before + 0x14) = behind; else *first = behind;
        if (behind) *(Byte **)(behind + 0x18) = before;
        DWORD_AT(group_, 0x0c) = forcedHere[i]->b;
        for (before = 0, behind = *first; behind && (long)DWORD_AT(behind, 0x0c) > forcedHere[i]->b; behind = *(Byte **)(behind + 0x14))
            before = behind;
        *(Byte **)(group_ + 0x14) = behind;
        *(Byte **)(group_ + 0x18) = before;
        if (before) *(Byte **)(before + 0x14) = group_; else *first = group_;
        if (behind) *(Byte **)(behind + 0x18) = group_;
    }
}

static int isIn(const Byte *set, Dword member)
{
    return ((int (__fastcall *)(const Byte *, Dword))(real + PLACE_setHas))(set, member);
}

/* color I R: the choice I among the groups is the register R, if that is left for it. */
static void __cdecl forceColor(Registers *r)
{
    const Force *one;
    enterBody();
    moveForced();
    one = due("color", choices++);
    if (one && isIn(*(Byte **)(r->ebx + 0x20), one->b)) r->edi = one->b;
}

/* turn I P: at the request I it is the turn of the register at the place P. */
static void __cdecl forceTurn(Registers *r)
{
    const Force *one;
    enterBody();
    one = due("turn", requests++);
    if (one) DWORD_AT(real, PLACE_scratchCursor) = (Dword)(real + PLACE_registerPreferenceOrder + 4 * one->b);
}

/* taken I P: the look I for a free register begins behind the place P. */
static void __cdecl forceLook(Registers *r)
{
    const Force *one;
    enterBody();
    one = due("taken", looks++);
    if (one) DWORD_AT(real, PLACE_freeRegisterCursor) = one->b;
}

/* first V W: the value V of the frame takes its place before W. */
static void __cdecl forceFirst(Registers *r)
{
    Byte **at, *value;
    int i;
    enterBody();
    for (i = 0; i < hereCount; ++i) {
        if (strcmp(forcedHere[i]->kind, "first")) continue;
        for (at = (Byte **)(real + PLACE_stackSymbolList); *at && DWORD_AT(*at, 0x38) != (Dword)forcedHere[i]->a; at = (Byte **)(*at + 0x2c))
            ;
        value = *at;
        if (!value) continue;
        *at = *(Byte **)(value + 0x2c);
        for (at = (Byte **)(real + PLACE_stackSymbolList); *at && DWORD_AT(*at, 0x38) != (Dword)forcedHere[i]->b; at = (Byte **)(*at + 0x2c))
            ;
        *(Byte **)(value + 0x2c) = *at, *at = value;
    }
}

/* exchange I J: the places I and J of the frame are given in the other order. */
static void __cdecl forceExchange(Registers *r)
{
    Byte *bins = *(Byte **)(real + PLACE_stackBins), kept_[20];
    Dword count = DWORD_AT(real, PLACE_stackBinCount);
    int i;
    enterBody();
    for (i = 0; i < hereCount; ++i)
        if (!strcmp(forcedHere[i]->kind, "exchange") && (Dword)forcedHere[i]->a < count && (Dword)forcedHere[i]->b < count) {
            memcpy(kept_, bins + 20 * forcedHere[i]->a, 20);
            memcpy(bins + 20 * forcedHere[i]->a, bins + 20 * forcedHere[i]->b, 20);
            memcpy(bins + 20 * forcedHere[i]->b, kept_, 20);
        }
}

/* before: the function before had the other kind of frame. */
static void __cdecl forceFrame(Registers *r)
{
    static const char *exchanged;
    enter(*(char **)(*(Byte **)r->ecx + 0x18));
    if (due("before", 0) && exchanged != forcedFunction) {
        exchanged = forcedFunction;
        DWORD_AT(real, PLACE_frameByEsp) = DWORD_AT(real, PLACE_slotsByEsp) = !DWORD_AT(real, PLACE_frameByEsp);
    }
}

/* end I 1|0: the pair I of jumps to one label is joined, as if it saved enough, or left. */
static void __cdecl forceEnd(Registers *r)
{
    const Force *one = due("end", ends++);
    if (one && one->b) SHORT_AT(r->ebp, 0x12) = 100;
    else if (one) STACK(r, 0x18) = 0;
}

/* fall I: the jump I and the code in front of its label are left. */
static void __cdecl forceFall(Registers *r)
{
    if (due("fall", falls++)) STACK(r, 0x10) = 0;
}

/* exit I 1|0: the block of the exit I is copied to the jump, or left. */
static void __cdecl forceExit(Registers *r)
{
    const Force *one = due("exit", exits++);
    if (one) r->ebp = one->b ? 0 : 1000;
}

/* ---- hooks --------------------------------------------------------------------------------------------------- */

typedef void (__cdecl *Handler)(Registers *);

typedef struct {
    const char *name;
    Dword rva;
    int size;                                   /* of the whole instructions that the jump covers */
    const char *bytes, *mask;                   /* mask: 0 where an address stands */
    Handler handler;
} Hook;

static const Hook inlineHooks[] = {
    {HOOK_inlineRoot, onRoot},
    {HOOK_inlineCallTuple, onCall},
    {HOOK_inlineCandidateListed, onListed},
    {HOOK_inlineArgumentRefusal, onArgument},
    {HOOK_inlineSiteTest, onSite},
    {HOOK_inlineContextRefusal, onStatement},
    {HOOK_inlineBodyFetched, onCopy},
    {HOOK_inlineExpanded, onExpanded},
};

static const Hook flowHooks[] = {
    {HOOK_optimizeFlow, onFlow},
    {HOOK_frameAddressed, onFrame},
    {HOOK_jumpsToLabel, onJumps},
    {HOOK_tailMergeOtherTest, onPair},
    {HOOK_tailsJoined, onJoined},
    {HOOK_labelUnentered, onUnentered},
    {HOOK_unenteredPairTest, onUnenteredPair},
    {HOOK_unenteredPairJoined, onPutInFront},
    {HOOK_tailMergeTest, onFall},
    {HOOK_fallJoined, onFallJoined},
    {HOOK_exitCopyTest, onExitTest},
    {HOOK_exitMoved, onExitMoved},
    {HOOK_exitCopied, onExitCopied},
};

static const Hook registerHooks[] = {
    {HOOK_priorityOfReference, onBlock},
    {HOOK_priorityOfBlock, onBlock},
    {HOOK_nextGroup, onNextGroup},
    {HOOK_byteRegisterKept, onByteKept},
    {HOOK_byteRegisterLeft, onByteLeft},
    {HOOK_chooseGroupRegister, onChoice},
    {HOOK_groupRegisterChosen, onChosen},
    {HOOK_scratchRequest, onRequest},
    {HOOK_storeTemporaryBinding, onBound},
    {HOOK_freeRegister, onFree},
    {HOOK_loadTakenOut, onLoadTaken},
    {HOOK_storeTakenOut, onStoreTaken},
    {HOOK_assignStackBins, onStackValues},
    {HOOK_stackBinsReady, onBins},
    {HOOK_instructionWritten, onInstruction},
    {HOOK_operandsEvaluated, onOperands},
};

static const Hook rankHooks[] = {
    {HOOK_leafRanked, onLeafRanked},
    {HOOK_expressionRanked, onExpressionRanked},
    {HOOK_compareOperandRanks, onCompared},
};

static void relative(Byte *at, Byte opcode, const Byte *to)
{
    at[0] = opcode;
    *(long *)(at + 1) = (long)(to - (at + 5));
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
    at = stub = (Byte *)VirtualAlloc(0, 64, MEM_COMMIT, PAGE_EXECUTE_READWRITE);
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

static const Hook forceHooks[] = {
    {HOOK_nextFunction, forceNext},
    {HOOK_inlineRoot, forceCost},
    {HOOK_inlineSiteTest, forceSite},
    {HOOK_inlineBudgetTest, forceBudget},
    {HOOK_globalOptPhaseFlagRead, forcePhase},
    {HOOK_compareOperandRanks, forceCompared},
    {HOOK_operandsEvaluated, forceEvaluated},
    {HOOK_constantBucket, forceBucket},
    {HOOK_prioritiesDone, forcePriority},
    {HOOK_groupRegisterChosen, forceColor},
    {HOOK_scratchRequest, forceTurn},
    {HOOK_freeRegister, forceLook},
    {HOOK_assignStackBins, forceFirst},
    {HOOK_stackBinsReady, forceExchange},
    {HOOK_optimizeFlow, forceFrame},
    {HOOK_tailMergeOtherTest, forceEnd},
    {HOOK_tailMergeTest, forceFall},
    {HOOK_exitCopyTest, forceExit},
};

#define COUNT(hooks) ((int)(sizeof hooks / sizeof *hooks))

static int forced[COUNT(forceHooks)];           /* those that stand already, in front of a trace */

/* The file that a variable names, with all hooks of its events in place. 0: no such variable. */
static int start(const char *variable, FILE **file, const Hook *hooks, int count)
{
    char name[MAX_PATH];
    int i, k;
    if (!GetEnvironmentVariableA(variable, name, sizeof name))
        return 0;
    *file = fopen(name, "w");
    if (!*file) return fail("cannot write", name);
    for (i = 0; i < count; ++i) {
        for (k = forceCount ? 0 : COUNT(forceHooks); k < COUNT(forceHooks) && forceHooks[k].rva != hooks[i].rva; ++k)
            ;
        if (k < COUNT(forceHooks)) forced[k] = 1;
        if (install(&hooks[i], k < COUNT(forceHooks) ? forceHooks[k].handler : 0, hooks[i].handler)) return 1;
    }
    return 0;
}

static int startForces(void)
{
    int i;
    for (i = 0; forceCount && i < COUNT(forceHooks); ++i)
        if (!forced[i] && install(&forceHooks[i], forceHooks[i].handler, 0)) return 1;
    return 0;
}

static void finish(FILE *file)
{
    if (!file) return;
    fprintf(file, "end\n");
    fclose(file);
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
        if (!CopyFileA(save ? theirs : ours, save ? ours : theirs, FALSE))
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

static HINSTANCE self;

BOOL WINAPI DllMain(HINSTANCE instance, DWORD why, LPVOID reserved)
{
    self = instance;
    return TRUE;
}

/* Whether this is the copy that stands in the place of a first pass. */
static int isFirstPass(void)
{
    char name[MAX_PATH], *leaf;
    return GetModuleFileNameA(self, name, sizeof name) && (leaf = strrchr(name, '\\')) != 0 && !_strnicmp(leaf, "\\c1", 3);
}

int __stdcall InvokeCompilerPass(int argc, char **argv, int last)
{
    char name[MAX_PATH];
    int i, k, code;
    if (isFirstPass())
        return 0;
    if (load() || copyStreams("VC6_SAVE", argc, argv, 1) || copyStreams("VC6_FEED", argc, argv, 0))
        return 2;
    if (GetEnvironmentVariableA("VC6_BREAK", name, sizeof name)) {
        for (i = k = 0; i < argc; ++i)
            if (strcmp(argv[i], "-Gy")) argv[k++] = argv[i];
        if (k == argc) return fail("no option", "-Gy"), 2;
        argc = k;
    }
    if (readForces() || start("VC6_TRACE", &trace, inlineHooks, COUNT(inlineHooks))
        || start("VC6_FLOW", &flow, flowHooks, COUNT(flowHooks))
        || start("VC6_REGISTERS", &registers, registerHooks, COUNT(registerHooks))
        || start("VC6_RANKS", &ranks, rankHooks, COUNT(rankHooks)) || startForces())
        return 2;
    if (GetEnvironmentVariableA("VC6_MORE", name, sizeof name))
        more = strtoul(name, 0, 10);
    code = ((Invoke)GetProcAddress((HMODULE)real, "_InvokeCompilerPass@12"))(argc, argv, last);
    finish(trace);
    finish(flow);
    finish(registers);
    finish(ranks);
    return code;
}

int __stdcall AbortCompilerPass(int code)
{
    return isFirstPass() || load() ? 0 : ((Abort)GetProcAddress((HMODULE)real, "_AbortCompilerPass@4"))(code);
}
