/* The heap of the compiler's first pass, calculated from the requests that memory.c has written. homm4.vc6.heap compiles this for the
 * machine that it runs on and calls the two functions at the end:
 *
 *   replay   the keys of all classes, and how far the conditions about them hold
 *   search   which plain declarations make all of them hold
 *
 * The heap only grows. A pool takes a block from its end when it has no room for a request: up to the next boundary of a page, and behind
 * that as many whole pages as the request needs. What no pool takes is put at the end of the heap itself.
 *
 *      boundaries of pages   |               |               |               |
 *      heap              ...###########|bbbbbbbbbbbbbbbbbbbbb|####|cccccccccccc...
 *                            records      block of a pool   records
 *
 * One more request moves everything behind it by its own size, up to the next block of a pool, and from there on by another amount.
 * Between two blocks a pool only counts bytes, so `run` jumps from one new block to the next.
 */
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { PAGE = 4096, POOLS = 10, HEAP = 10, FIRST = 11 };        /* FIRST: the pool of this number gets its first block */
enum { CHANGES = 8, TIMES = 16 };                               /* the most changes in one state, and declarations in one change */
enum { WRITTEN = 1, UNWRITTEN = 2 };

/* What decides the order of two classes: bits 2 to 13 of the address of their records. */
static int key(long address) { return (int)(address >> 2 & 0xfff); }

/* The key of the class `later` is above, or below, that of the class `other`, which stands in front of it. A class of the precompiled
 * header has no number here: then `other` is -1 minus its key. */
typedef struct { int later, other, above; } Condition;

typedef struct {
    int requests, classes, conditions, places, kinds;
    const unsigned *request;            /* bytes * 16 + from where */
    const int *record;                  /* the request of each class */
    const Condition *condition;         /* in the order of `later` */
    const char *role;                   /* one condition more: of these classes the lowest one is UNWRITTEN. Null: no such condition */
    int lowestWritten;                  /* the lowest key of those that are WRITTEN and stand in the precompiled header */
    const int *place;                   /* declarations can stand in front of these requests */
    const int *kind;                    /* the kind k asks for asked[kind[k]] to asked[kind[k + 1]] */
    const unsigned *asked;
} Unit;

typedef struct { int place, times, kind; } Change;
typedef struct { int count; Change change[CHANGES]; } Answer;

typedef struct { long end; int left[POOLS]; } State;            /* the end of the heap, and the room in the open block of each pool */

/* ---- the unit, prepared -------------------------------------------------------------------------------------------- */

static const Unit *u;
static int *direct;                     /* direct[i]: bytes that go to the heap itself in front of the request i */
static int count[POOLS];                /* requests of each pool */
static int *at[POOLS], *sum[POOLS];     /* their numbers, and the bytes in front of each */
static int *passed;                     /* passed[place * POOLS + pool]: requests of a pool in front of a place */
static int *firstClass;                 /* the first class behind a place */

static void *room(size_t items, size_t size)
{
    void *found = malloc((items + 2) * size);
    if (!found) abort();
    return found;
}

static void prepare(const Unit *unit)
{
    int i, k, p, pool, given[POOLS] = {0};
    u = unit;
    direct = room(u->requests, sizeof *direct);
    passed = room((size_t)u->places * POOLS, sizeof *passed);
    firstClass = room(u->places, sizeof *firstClass);
    memset(count, 0, sizeof count);
    for (i = direct[0] = 0; i < u->requests; ++i) {
        int from = u->request[i] & 15, bytes = (int)(u->request[i] >> 4);
        direct[i + 1] = direct[i] + (from == HEAP ? bytes : 0);
        if (from == FIRST) ++count[bytes]; else if (from < POOLS) ++count[from];
    }
    for (pool = 0; pool < POOLS; ++pool) {
        at[pool] = room(count[pool], sizeof **at);
        sum[pool] = room(count[pool], sizeof **sum);
        sum[pool][0] = count[pool] = 0;
    }
    /* The first block of a pool is a request for no bytes: the pool has no block yet, so it takes one. */
    for (i = 0; i < u->requests; ++i) {
        int from = u->request[i] & 15, bytes = (int)(u->request[i] >> 4);
        if (from == HEAP || from == FIRST && given[bytes]) continue;
        if (from == FIRST) from = bytes, bytes = 0;
        given[from] = 1;
        k = count[from]++;
        at[from][k] = i;
        sum[from][k + 1] = sum[from][k] + bytes;
    }
    for (p = 0; p < u->places; ++p) {
        for (pool = 0; pool < POOLS; ++pool) {
            k = p ? passed[(p - 1) * POOLS + pool] : 0;
            while (k < count[pool] && at[pool][k] < u->place[p]) ++k;
            passed[p * POOLS + pool] = k;
        }
        k = p ? firstClass[p - 1] : 0;
        while (k < u->classes && u->record[k] < u->place[p]) ++k;
        firstClass[p] = k;
    }
}

static void release(void)
{
    int pool;
    for (pool = 0; pool < POOLS; ++pool) free(at[pool]), free(sum[pool]);
    free(direct), free(passed), free(firstClass);
}

/* ---- the heap -------------------------------------------------------------------------------------------------------- */

/* The end of a block that is taken at `address` for a request. */
static long blockEnd(long address, int bytes)
{
    return ((address + PAGE - 1) / PAGE + (bytes - 1) / PAGE + 1) * PAGE;
}

static void take(State *s, unsigned request)
{
    int from = request & 15, bytes = (int)(request >> 4);
    if (from == HEAP) {
        s->end += bytes;
        return;
    }
    if (bytes > s->left[from]) {
        long end = blockEnd(s->end, bytes);
        s->left[from] = (int)(end - s->end);
        s->end = end;
    }
    s->left[from] -= bytes;
}

static void declare(State *s, int times, int kind)
{
    int i;
    while (times--)
        for (i = u->kind[kind]; i < u->kind[kind + 1]; ++i) take(s, u->asked[i]);
}

/* The first request of a pool, from the number `from` on, for which `left` bytes are not enough. */
static int exhausted(int pool, int from, int left)
{
    const int *bytes = sum[pool];
    long most = (long)bytes[from] + left;
    int low = from, high, step = 8;
    if (bytes[count[pool]] <= most) return count[pool];
    while (low + step < count[pool] && bytes[low + step] <= most) low += step, step *= 2;
    high = low + step < count[pool] ? low + step : count[pool];
    while (high - low > 1) {
        int middle = (low + high) / 2;
        if (bytes[middle] <= most) low = middle; else high = middle;
    }
    return low;
}

static int holds(const Condition *c, int mine, int first, const int *before, const int *keys)
{
    int other = c->other < 0 ? -1 - c->other : c->other < first ? before[c->other] : keys[c->other];
    return c->above ? other < mine : mine < other;
}

static int unwrittenIsLowest(int first, const int *before, const int *keys)
{
    int k, written = u->lowestWritten, unwritten = 1 << 20;
    for (k = 0; k < u->classes; ++k) {
        int mine = k < first ? before[k] : keys[k];
        if (u->role[k] == WRITTEN && mine < written) written = mine;
        if (u->role[k] == UNWRITTEN && mine < unwritten) unwritten = mine;
    }
    return unwritten < written;
}

/* Go on from a place in the state s, or from the start (place -1). The keys of the classes in front of it are in `before`, the others
 * go to `keys`. Returns the request of the first class whose condition does not hold; the number of requests if all hold.
 * states: if not null, the state at each place behind this one is put there. */
static int run(State s, int place, const int *before, int *keys, State *states)
{
    int start = place < 0 ? 0 : u->place[place], first = place < 0 ? 0 : firstClass[place], next = place + 1;
    int class_ = first, condition = 0, pool, i;
    int from[POOLS], left[POOLS], stop[POOLS];
    long base = s.end - direct[start];                  /* the end of the heap at the request i is base + direct[i] */
    while (condition < u->conditions && u->condition[condition].later < first) ++condition;
    for (pool = 0; pool < POOLS; ++pool) {
        from[pool] = place < 0 ? 0 : passed[place * POOLS + pool];
        left[pool] = s.left[pool];
        stop[pool] = exhausted(pool, from[pool], left[pool]);
    }
    for (;;) {
        int event = u->requests, who = -1;              /* the next request that needs a new block */
        for (pool = 0; pool < POOLS; ++pool)
            if (stop[pool] < count[pool] && at[pool][stop[pool]] < event) event = at[pool][stop[pool]], who = pool;
        for (; states && next < u->places && u->place[next] <= event; ++next) {
            states[next].end = base + direct[u->place[next]];
            for (pool = 0; pool < POOLS; ++pool)
                states[next].left[pool] = left[pool] - (sum[pool][passed[next * POOLS + pool]] - sum[pool][from[pool]]);
        }
        for (; class_ < u->classes && u->record[class_] < event; ++class_) {
            keys[class_] = key(base + direct[u->record[class_]]);
            for (; condition < u->conditions && u->condition[condition].later == class_; ++condition)
                if (!holds(&u->condition[condition], keys[class_], first, before, keys)) return u->record[class_];
        }
        if (who < 0 || class_ == u->classes && !states) break;
        {
            long address = base + direct[event], end;
            i = stop[who];
            end = blockEnd(address, sum[who][i + 1] - sum[who][i]);
            base += end - address;
            left[who] = (int)(end - address);
            from[who] = i;
            stop[who] = exhausted(who, i, left[who]);
        }
    }
    return u->role && !unwrittenIsLowest(first, before, keys) ? u->requests - 1 : u->requests;
}

static State empty(void)
{
    State s;
    int pool;
    s.end = 0;
    for (pool = 0; pool < POOLS; ++pool) s.left[pool] = -1;
    return s;
}

/* ---- the search -------------------------------------------------------------------------------------------------------- */

static unsigned long long chance;

static int random_(int below)
{
    chance ^= chance << 13, chance ^= chance >> 7, chance ^= chance << 17;
    return (int)(chance % (unsigned)below);
}

static double now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec * 1e-9;
}

/* 1 1 2 1 1 2 4 1 1 2 1 1 2 4 8 ...: mostly short attempts, sometimes a long one (Luby, Sinclair and Zuckerman, 1993). */
static long patience(long round)
{
    long power = 1;
    while (power - 1 < round) power *= 2;
    while (power - 1 != round) {
        round -= power / 2 - 1;
        for (power = 1; power - 1 < round; power *= 2)
            ;
    }
    return power / 2;
}

/* The last place that stands in front of the request, or -1. */
static int lastPlace(int request)
{
    int low = 0, high = u->places;
    while (low < high) {
        int middle = (low + high) / 2;
        if (u->place[middle] <= request) low = middle + 1; else high = middle;
    }
    return low - 1;
}

/* The keys of all classes. Returns what `run` returns. */
int replay(const Unit *unit, int *keys)
{
    Unit all = *unit;
    int found;
    prepare(unit);
    found = run(empty(), -1, 0, keys, 0);
    all.conditions = 0, all.role = 0, u = &all;
    run(empty(), -1, 0, keys, 0);
    release();
    return found;
}

/* Up to `most` answers. First one kind of declaration at each place, up to six times. If there is no such answer, attempts of up to
 * CHANGES changes: each lets the conditions hold further than the one before it, and stands behind it. */
int search(const Unit *unit, double seconds, int most, Answer *answers)
{
    int found = 0, start, kind, times, place;
    long tried = 0, round;
    double end = now() + seconds;
    int *before, *mine, *keys;
    State *states, *here;
    prepare(unit);
    before = room(u->classes, sizeof *before), mine = room(u->classes, sizeof *mine), keys = room(u->classes, sizeof *keys);
    states = room(u->places, sizeof *states), here = room(u->places, sizeof *here);
    chance = 88172645463325252ULL;
    start = run(empty(), -1, 0, before, states);
    for (kind = 0; kind < u->kinds && found < most; ++kind)
        for (times = 1; times <= 6 && found < most; ++times)
            for (place = 0; place < u->places && u->place[place] <= start && found < most; ++place) {
                State s = states[place];
                declare(&s, times, kind);
                if (run(s, place, before, keys, 0) == u->requests)
                    answers[found].count = 1, answers[found].change[0] = (Change){place, times, kind}, ++found;
                if (!(++tried & 255) && now() > end) goto done;
            }
    if (found) goto done;
    for (round = 1; start < u->requests && u->places && found < most && now() < end; ++round) {
        long left = 20000 * patience(round);
        int far = start, last = 0;
        Answer answer;
        answer.count = 0;
        memcpy(mine, before, u->classes * sizeof *mine);
        memcpy(here, states, u->places * sizeof *here);
        while (left-- > 0 && ((++tried & 1023) || now() < end)) {
            int high = lastPlace(far), reached;
            State s;
            if (high < last || answer.count == CHANGES) break;
            place = random_(3) && high - last >= 6 ? high - random_(6) : last + random_(high - last + 1);
            for (times = 1; times < TIMES && random_(3); ++times)
                ;
            kind = random_(u->kinds);
            s = here[place];
            declare(&s, times, kind);
            reached = run(s, place, mine, keys, 0);
            if (reached <= far) continue;
            answer.change[answer.count++] = (Change){place, times, kind};
            if (reached == u->requests) {
                answers[found++] = answer;
                break;
            }
            run(s, place, mine, keys, here);
            here[place] = s;
            memcpy(mine + firstClass[place], keys + firstClass[place], (u->classes - firstClass[place]) * sizeof *mine);
            far = reached, last = place, left = 20000 * patience(round);
        }
    }
done:
    free(before), free(mine), free(keys), free(states), free(here);
    release();
    return found;
}
