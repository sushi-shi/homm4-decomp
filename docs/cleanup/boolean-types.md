# `bool`, `true` and `false`

A value that only says yes or no is a `bool`, and it gets `true` and `false`. A number stays a number, also where it is only
ever 0 or 1.

## What proves the type

The linker map of the debug build of October 2002 has the decorated name of each function, and Visual C++ writes `bool` as
`_N` in it. 2,911 of 24,586 names have one:

    ?can_retreat@t_battlefield@@QBE_N_N...   bool can_retreat(bool, ...)

`H` is an `int`, `E` an `unsigned char`, `D` a `char`. The names of static members and of variables have their type as well.
A local variable and a member have none. There the code decides: a `bool` that is copied from a comparison takes one byte,
and the return of a function that is `bool` is tested with `test al, al`. If both fit, take the type of what is stored there.

`BOOL`, `BYTE` and `HRESULT` belong to Windows and stay where a function of Windows asks for them. Turn a `BOOL` into a `bool`
with a comparison, `!= 0`.

## Conditions

Write `if (is_ready)` and `if (!is_ready)`. The game has places where the code compares with the number 1 in earnest,
`cmp al, 1`, which `== true` gives and nothing else. These have a row in
[config/reviews/debt.tsv](../../config/reviews/debt.tsv) that says so. `== true` in any other place is a leftover: it costs
the inliner more than the plain form, so it can also be a device by accident.

## How to search

```sh
homm4 debt --sites "0 or 1 as bool"              # a number where a bool is wanted
homm4 debt --sites "true or false as number"     # a bool where a number is wanted, or a comparison with one
grep -P "\tFUNCTION_NAME\t" config/symbols/functions.tsv
```

On 25 December 2026: none of the first kind; 23 open places of the second in 10 files, and 67 that stay.

Open are three kinds: `adv_blacksmith` compares `allowed[...] == false` three times, `adventure_object_memory_cache` has
`is_empty(global_id) == true` four times, and some lists of flags are made with `std::vector<unsigned char>` or
`std::vector<int>` and get `true`. Look there at the element type first: `std::vector<bool>` packs its bits, so a
list of numbers can be a choice of the authors and then stays, with a row.
