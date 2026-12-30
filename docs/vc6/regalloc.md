# Registers and places in the frame

When a function has the calls and the shape of the original and still differs, a value has another register, or another
place in the frame. `homm4 vc6 registers TARGET` names the first such value in the order in which the compiler decides, and
what decided it. Look only at that one: every later decision knows the earlier ones, and most differences follow from the first.

`homm4 vc6 check` works out all decisions from the rules below and compares them with what the compiler did. Names in `code
style` are places of `config/vc6/names.tsv`.

```
 cutExpression          which operand of an operation is evaluated first           by rank
        |
 allocateRegisters      groups: values that live over more than one statement      by priority
        |
 scratchRequest         temporaries: values inside of one statement                in the order of the code
        |
 freeRegister           values of memory, taken out of an instruction              each block from its end
        |
 assignStackBins        the frame: values that have no register                    by size and references
```

A value that a call or an instruction wants in one register (arguments in ECX, results in EAX, `rep movs`, the count of a
shift) is not decided here. It bars its register for all values that live there.

## The order of operands

Before the registers, the compiler gives every operand a rank (`compareOperandRanks`) and decides with it:

- The operands of `+`, `*`, `&` and `|` are sorted, the largest rank first (`rankAndSortOperands`). To swap them in the
  source changes nothing.
- `-`, `<` and the like keep the order of the source, but of their two operands the one with the larger rank is evaluated
  first. With equal ranks, and for floating point, that is the first one.

A rank has three parts, the first is the most important:

1. demand: 0 for a value that is ready, more for one that needs registers of its own; 8 for the result of a call;
2. cost: about the number of steps;
3. a hash of 16 bits (`hashOperand`). It decides only between operands that look alike, such as two locals or two getters.

| operand | hash |
|:---|:---|
| a local or a parameter | its number x 32. Numbers are given where the function mentions a variable first: the later one is the larger one and goes first (up to number 2,047). `int i;` alone mentions nothing |
| the value of an expression that the function uses again | its number x 64. Each distinct expression gets the next number, in the order of the code, with the calls that were replaced by a copy |
| a load from memory | the hash of its address x 256, and a little for the kind of the load. So only the last two bits of an expression's number count |
| the address of a variable; a function | its number. The first pass numbers all functions of the unit in the order in which it meets them, so everything that the headers declare in front counts |
| an expression, also the result of a call | the sum of the hashes of its operands, each shifted by its place, and a number for the operation |
| a constant | its value |

When the first difference stands in a line with such a pair, `homm4 vc6 registers` names the two operands, and how many
expressions or symbols more or fewer in front of them turn them round. Three cases:

- `t_paletted_16_layer::copy` had `lea ebx, [edi + ecx]` for `[ecx + edi]`, in `right = i + next`. Both are locals of the
  same cost, so the original mentions `i` before `next`, although it sets `next` first: `i` is an older variable of the function.
- `copy_backward` of `t_bitmap_layer_24` calls `size()` before `capacity()` where ours did the opposite. The
  command asks for 1,454 symbols more; by trial with empty declarations it took 1,452. The standard headers of
  `image_sequence.h` stood behind those of the game; in front of them they add 1,754. Anything else that adds as many in front
  does the same, such as a larger precompiled header.
- `get_class_name` and `get_class_description` ended with `[ecx + eax]` for `[eax + ecx]`: a loaded pointer and a length. The
  original has one distinct expression more in front of them, or three fewer. Nothing in front of the function counts, neither
  declarations nor headers nor other functions. It was in `set_data`, which is copied into both: `k_class_properties[c] = data`
  converts the entry in the assignment, where ours had a local object for it. `set_data` itself has the same code either way, in
  the debug build, too. So look into the functions that are copied, also into those that are exact.

- The same two calls, `size()` before `capacity()`, stood the other way round in ours in `OnInitDialog` of the events page of the
  campaign editor (0x508020). The command asked for 9,717 to 9,828 symbols more, and 9,770 empty declarations gave the original's
  code, in two units. That was no proof: the objects of the calls are locals, and their numbers count as well. With the loop in front
  of the assignment in a member function of its own, and the loop behind it written out, the argument has a larger number than
  `this`, and the function is exact with our headers. So when only one of several equal statements is turned, look for a local first.

**The numbers are not only a sum over what stands in front.**

- Expressions begin at a multiple of 32 above the variables and temporaries of the whole function, at least at 129: with 8 locals
  at 129, with 12 at 161, with 32 at 225. The second pass begins in the same way above everything of the first. So statements
  behind the pair count, too.
- The hashes repeat, those of expressions every 1,024 numbers, of loads every 4, of variables every 2,048. So the original's order
  asks for a window, not for one number.

What a spelling costs in distinct expressions, measured in several functions:

| spelling | expressions |
|:---|:---|
| `bool b = f(); if (b)` for `if (f())` | +2 |
| a second loop with a variable of its own | +2 to +9 |
| `i != 2` or `i <= 1` beside `i < 2` | +1 to +3 |
| a condition on a local whose value is known | +1 |
| `a = b` with a conversion by a constructor for `T t(b); a = t;` | +1 or -3 |
| `== true` | -1 |
| `do ... while` for `for` | -1 |
| a pointer for an index | -2 |
| a getter for a field, a reference or a local for the same value, `x++` for `x += 1`, `while` for `for`, `!x` for `x == 0`, an `assert`, an unused local | mostly 0 |

### How many symbols stood in front

A function whose code depends on the numbers of the functions that it calls is a witness for the size of the original's
headers. `homm4 vc6 symbols` works out every hash of the units, finds such functions, compiles each of them in every form
that these numbers can give it, and tells for which numbers of further symbols it is the original's. What it says about the
precompiled header stands in [the matching guide](../matching/README.md#the-precompiled-header).

- One declaration of a function, a variable or a type in front moves the numbers by one. Functions that the compiler knows by
  itself keep theirs, and headers behind `<string>` do not move the functions of `<string>`.
- The number is that of the precompiled header and of the headers of the unit together. A unit with incomplete headers is a
  poor witness.
- The address of a static has such a number, too, and the compiler meets it through a table of 64 lists. A local static takes its
  number where its function is defined. `t_adventure_map::choose_next_month_creature` has `get_respawn_as_land_creature`
  copied into it and turns with the number of the two statics there: two loads change places. What stands between the two functions
  does nothing, and in front of them any declaration counts, an inline function twice. 28 of the 64 numbers give the original's
  code there, 27 in `t_new_map_item::set` of `new_map_dialog`. When `adventure_frame.h` got the form of 2002, the first moved by 33
  numbers and the second by 3, and both turned over. So such a function does not say what is missing. It only confirms what something
  else shows, and it is worth a look when the headers no longer change.
  Asking both compilers narrows the choice: that of the Chinese edition has numbers of its own for the first function, and only 9
  of the 64 give the code of both programs. The second function takes every number there.
  [Which they are](counters.md#a-function-that-falls-when-its-unit-reads-a-header-more).

## Groups

A group is one life of a variable, of a parameter, of a constant, or of a value that the compiler computes once and uses again.
Two lives of one variable that do not touch are two groups. So it matters where a variable is set again, and
in which scope it is declared, but not its name.

**Priority.** For each block of the code, with F = number of different values that the block refers to x 2^(depth of loops):

- the block refers to the group: + F for each reference;
- the group only lives through it: - F.

The blocks are those that jumps and labels make, and a call that was replaced by a copy brings its own. A short life with many
references comes first; a long one through large blocks that do not use it comes late.

So the same machine code can come from two texts with other priorities. The end that two branches share is one piece in the
code, but it counts where the text has it:

    if (a) x = p; else x = q;               x and x / 2 are two values of the block behind the branches
    x /= 2;
    if (a) x = p / 2; else x = q / 2;       that block has only x; the compiler joins the two divisions later

Each group in that block has a smaller F in the second text. In `draw_adventure_tile` 0x0070a280 this puts `column_mask` in front of
`height`. Complete's code is the same for both texts; with `/Gr`, as in the campaign editor and the old games, it is not.

**Order** (`nextGroup`). The largest priority first. Equal: the group whose last definition stands in a later block. Still equal:
the one with the higher number, the one that the compiler met later.
The compiler meets constants and the addresses of variables through a table with 64 lists, by the value or by the number of the
variable. So a few declarations more in front can turn the order of two equal groups, and 64 more turn it back.
`set_requirements` of `skill_properties` is exact with 57 of 64 numbers.
A group that would not save anything (its weight is 0 or less) goes to the end, and stays in memory when it comes again. A
constant has one chance more: a register that it is copied to, if that is still free.

A value whose definition can be repeated at its use waits for the groups that the definition reads.

**Choice** (`chooseGroupRegister`). Of the registers that are left for the group, the one with the lowest cost; for equal costs the
first of EAX ECX EDX ESI EDI EBX EBP. The cost of a register is

- - 1 for each copy between the group and this register (an argument that goes into ECX, a result that comes in EAX);
- + 1 for each such copy of another group that lives at the same time, has no register yet, and could still have this one;
- + 100 x weight of such a group if this is the last register left for it.

**What is left for a group.** All registers but those that a call or an instruction in its life uses, and those that got into groups
that live at the same time and came before it. A value that is used as a byte needs EAX, ECX, EDX or EBX. Where such a
value lives and three of these four are in use, the groups there that can do without lose all four (`byteRegisterKept`,
`byteRegisterLeft`).

### After a cut

If too many values live at one place, the compiler cuts one of them, often a constant: each stretch that uses it becomes a group,
with a load in front. Then a new round begins. Blocks without a cut value keep what was worked out for them, the priorities too. Two
places in the code show such a round:

- **`p - 4` in the register of `p`.** For `t = p - c`, a `lea`, the group of `t` gets the - 1 for the register of `p` only if its
  block is worked out again after `p` got one. So `p ? p - 4 : 0` ends as `add eax, -4` where a value was cut between the two choices,
  and as `lea ecx, [eax-4]` where none was. The source is the same in both. In `t_adventure_frame::~t_adventure_frame` the group of
  `t` and that of another address had the same priority. One local in a function that is copied into the next block turned them.
- **The order of loads.** The loads in front of a block stand in the order of the group numbers. A cut takes the groups by ascending
  number, and each new group takes the number that was released last. So the order often turns round. All lives of a variable get
  their first numbers together, where the variable is first used: with one `int i` for two loops, the `i` of the second loop has a
  lower number than a variable that is first used between them. `t_adventure_frame::evaluate_victory_condition` loads `text_count` before
  `i` for that reason.

## Temporaries

The value of `a + b` on its way into a call is a temporary. They come in the order of the code (`scratchRequest`):

1. The value goes on into a certain register, and that one is free: this one.
2. Else EAX, ECX and EDX in turn: from `scratchCursor` on, the first that is free. The turn goes on behind it. Only this
   step moves the turn, and it goes on over the whole function.
3. Else the first free register in the order above. EBP is not in it while the frame is addressed by it.
4. Else a register that holds something longer-lived: the compiler moves or stores that value. `homm4 vc6 check` counts
   these and does not work them out.

So a temporary that is one step off means that one more or one fewer took part in the turn before it. The usual cause is a
getter: its result, copied in place, comes in EAX without a turn, and the same field read directly takes one.

## Values taken out

Late, the compiler replaces `cmp [edx+4], eax` by a load into a free register and `cmp ecx, eax`, in each block from its end
(`freeRegister`). First come the registers that the function has used already, in turn, beginning at each block anew; then
any free one, in the order above.

## The frame

Every value without a register gets a place, and values that do not live at the same time can share it (`assignStackBins`).

1. The values stand in a list by size, the smallest first, then by references, the most first. Of equal ones, that comes first
   whose last reference stands first in the code. An address that is taken counts as one reference.
2. Each value takes the first place of a parameter that is large enough and free for its life; else the last of the places made
   so far whose size is at least half of its own; else a new one. A place grows to its largest value and adds up the
   references. In a frame by ESP of 0x70 bytes or more the places of the parameters are left alone.
3. If the places take more than 0x80 bytes, they are sorted by references for each byte (`sortBins`, thousandths, rounded down).
   This sort does not keep the order of equal ones.
4. The first place is the nearest to the register that the frame is addressed by: the lowest one by ESP, the highest one by EBP.
   A place begins at a multiple of its size, and of 4 at most; in a frame that is aligned for doubles (`and esp, -8`), of 8.
   A value that the finished code never uses gets no place. The command still counts it, so in 30 units the places behind such a
   value are 4 or 8 bytes off: `config/vc6/known-differences.tsv`.

**An object whose address is taken lives as long as its scope**, not from its first use to its last. One that is declared in the
outermost scope of the function shares its place with nothing, not even with a string that is gone before it is built. So a
frame that is a few bytes too large, or an object that shares a place with another one than in the original, can mean a block
`{ }` too many or too few. Example: the two timers in `find_potential_destinations` 0x0047e3e0 stand in one scope.

`homm4 sema diff` writes `<addr>` for the places of the frame, so such a difference shows only as a score a little below 100.
Compare the `sub esp` of both first. An object that shares its place with one of another block, and has no block of its own
to end in, was the local of an inline function: `OnPaint` 0x4f4580 of the campaign editor had its CRect in the place of a CDC,
and `get_client_size(CWnd const&)` gave both this function and `load_images` 0x4f4270, whose inline budget was off by a little.
Two loops whose iterators share a place while a third has its own were written with one variable for the two (0x4ea9c0).

Declarations have no order here. An exchange of two objects of the same class comes from the number of references, from
the life of one of them, or from the order in which the constructors run.

An object without members, or one whose members nothing sets, gets no place of its own. Only the unwind code of its
destructor names one, and that is where the count of the places stands when the compiler comes to the object. It goes through
the local variables in an order that depends on their names. So `lea ecx,[ebp-0x44]` in an unwind funclet, in the middle of
another object, says which of the variables come in front (their sizes add up to 0x40 there), and with other names of the
locals our place agrees (`copy_to_clipboard` and `paste_from_clipboard` of the editor). Nothing else in the function changes.

## From the answer to the source

| The command says | Look for |
|---|---|
| was free and costs the same; X has it in the original, *it came first* | the priority of X. It needs a reference more, a shorter life, or other values in its blocks; or the value named has one reference too many. With equal priorities: which of the two is set in a later block. To swap the operands of a `+` changes nothing |
| was taken, there the two do not live at the same time | the scope or the last use of one of them; a value computed again instead of kept |
| was free, but dearer | an argument or a result that goes through that register, in a call that ours has in another order |
| was not possible | a call or a copied function inside of the life of the value in ours that stands behind it in the original |
| EAX, ECX and EDX go in turn | a getter for a field, or a field for a getter, before the line; then a temporary more in an expression |
| another place in the frame | an object more or fewer, a reference more, a copy instead of a reference to it, an object in another scope |
| X is evaluated before Y: they cost the same | for locals, which of the two the function mentions first; for calls, the order of the headers; for values and loads, an expression more or fewer earlier in the function |
| a size or an offset is computed once more, or once less | the spelling. `offset * 2` and `offset * sizeof(short)` are one expression with the size in `new unsigned short[offset]`, `offset << 1` is another one |
| the code first has another form | begin there, and try each such place before the registers: a value computed one statement earlier can also set right a register further down. Leave out a `mov` between registers or from the frame: these follow from the registers |

## What is not worked out

The replay takes three things from the trace: the weight of a group (what a register for it saves), the registers that calls
and instructions bar when a group is seen for the first time, and which value is cut when there are too many. Everything
else in this file is predicted.
