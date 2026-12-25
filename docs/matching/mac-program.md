# The Mac program

CodeWarrior left many calls of small functions standing that Visual C++ copied into the caller. So the Mac program shows some of the
helpers that the original called, and `homm4 mac` lists the calls that stand there and that our source does not make.

**The list suggests, it proves nothing.** Two limits, and both hold for every row:

## The Mac is a lower bound, not the original

Both compilers copy helpers, only not the same ones:

```
 source      decomp() { a(); }        a() { b(); b(); }        b() { c(); }

 Mac         decomp() { b(); b(); }                            `a` was copied
 Windows     decomp() { c(); c(); }                            `a` and `b` were copied
 2002, /Od   decomp() { a(); }                                 nothing was copied
```

- A call has no row if ours reaches the function through any chain of helpers. If ours says `a();`, the Mac's `b(); b();` agrees.
- Never write the inner calls in place of an outer helper because the Mac shows them. We do not shape the source after the Mac.
- A call that the Mac lacks says nothing: it may have been copied there.
- The other way round, `b(); b();` in several functions can be an `a` that both compilers copied. These groups have a list of their own.

## The frame shows functions that both compilers copied

A helper that both compilers copied leaves no call, but its objects have their place in the frame of the Mac function. From the highest
address down stand

1. the named locals of the function itself, then its objects without a name (texts made for an argument, returned pointers),
2. the objects of the inline functions that it calls, in the order of the calls,
3. the objects of the functions that those call, and so on.

So an object that stands behind those of later calls came in through one function more. In `t_network_setup::process_message` the text that
`set_difficulty` makes stands behind the read failures of two later cases; in `receive_setup`, which calls `set_difficulty` itself, it
stands before them. That is the only trace of `receive_difficulty`. A second case is the test for the local player: of two equal tests in
one block the first has its pointer among the objects of the inline functions, the second among the function's own.

The order holds for objects of one size. Larger ones lie above smaller ones, whoever made them: in `t_town::read` first all of 12 bytes,
then of 8, then of 4, and in `open_gate` the rectangles of the copied `mark_gate` lie above the handler of `open_gate` itself. So compare a
text with texts, not with a rectangle.

**An argument counts one level deeper.** In `list.push_back(!f(x))` the objects of `f` stand where those of a function called by
`push_back` would, if both are copied, and so behind the objects of later calls. A model with CodeWarrior does the same. In
`t_dialog_caravan_creation::init_dialog` (`0x2d2a70`) the objects of `setup_pathfinder` in the loop look like a lost helper for this
reason, and nothing is lost. `T x(f())` and `T x = f()` give the same Mac code, so the frame cannot tell them apart.

CodeWarrior Pro 6 keeps the same order in a model of these two functions. A helper without an object of its own, and one that only gets or
returns a reference, leaves nothing there. The frame does not tell the helper's name, and not how it takes its parameters.

In five functions whose form is chosen or flagged each object of the frame has its place in our source, and none is left over:

| Function | Mac | What is there |
| --- | --- | --- |
| `t_adventure_ai::do_turn` | `0x6e270` | nothing between the first `flush` and `start_turn` |
| `t_town::read` | `0x4b9cf0` | the lists, the spell, the three sets of skills, the prisoner, the temporaries of `push_back` |
| `t_combat_creature::append_handler` | `0x20af20` | `old_handler` and the handlers handed on. The caller destroys the parameter there |
| `t_battlefield::open_gate`, with `mark_gate` copied | `0x179ed0` | the rectangle and the one that `get_open_rect` returns |
| `t_dialog_caravan_creation::update_text_and_creators` | `0x2ce3a0` | 48 texts and handlers from `0x130` down to `0x74`, without a gap and in the order of our source |

So what they lack is no helper with an object of its own. One that returns a number or a reference is still possible.

## The versions differ

The Mac program is 2.2.2, Complete is 3.0, and the debug build of October 2002 is older than both. A call that only the Mac has can be
code that changed. The US program of 2.2 for Windows decides where it can be asked: if Complete still has its code, the version is not
the reason. Else the row says `version may differ` and stands at the end.

## Code of its own

The Mac has the other byte order. Where Windows writes a whole array with one `write(stream, &m_funds, sizeof(m_funds))`, the Mac needs
`put` for each number. Network, sound and window code calls the Mac's system. Such rows are `cannot be told`, with that reason.

Two kinds of rows hint at something else than a lost helper. `type`: ours calls another overload or instance of the same function, such as
`get<int>` where the Mac has `get<unsigned long>`; the code of Complete is the same for both. And "only through a function of another
unit": ours does call it, but in a function that Visual C++ cannot copy there, perhaps an inline one of a header.

A function with the size and the calls of 2002 has no row, though 2002 does not say whom a call calls. If our source names the wrong one
of two functions with equal code, Complete and 2002 agree with it, and only the Mac shows it: its call leads to a function without a pair
whose code is that of a pair. `t_mini_map_renderer::on_moving_adv_object`, `t_abstract_adventure_map::on_object_sunk` and
`t_stationary_adventure_object::get_model_type` came back that way. In our source nobody called them.

## Who decides

Complete's own code first; then 2002, which copied nothing: one call at that place, or the inner ones; the Mac last. A function that has
the size and the calls of 2002 gets no row, and neither does a place that 2002 has as ours.

## Using it

```sh
homm4 init --mac-pef FILE --us-2.2-exe FILE     # once in a checkout; sizes and hashes are in config/project.toml
homm4 mac leads                                 # remake build/mac/leads.tsv and groups.tsv, print the first rows
homm4 mac calls 0x006326d0                      # one function; or a unit, or a name
```

```
t_town::visit_booster(bool, t_army *, t_town_building, t_window *)
  0x895970; Mac 0x4c0620, known by `calls`; 2002: size differs; US 2.2: the same code
  Mac                                                       ours
                                                            t_army::get_creatures()
  t_adv_object_map_info::get_owner() const                  t_adv_object_map_info::get_owner() const
  bitset<188>::test(unsigned int) const                     -
  t_abstract_town::has(t_town_building) const               -
```

The first line says nothing: CodeWarrior copied that helper. In the last two ours has nothing. A line such as `save_game() > ok_dialog`
on our side means that ours makes the call in a helper, which CodeWarrior copied.
`homm4 mac --help` explains the columns of the list. What became of a row, taken or refused, and why, goes into `config/reviews/mac.tsv`.

## The pairs

The Mac program has no names. `config/retail/mac-pairs.tsv` says which of its functions is which of ours, and `how` keeps the reason:
the virtual tables of the same type (`table`), the order in the file with texts, numbers and calls (`unit`), the calls around it in
functions that are known (`calls`), or somebody who read both (`read`). `homm4 mac pairs --write` remakes the table and keeps the rows
`read`. A pair can be wrong. With 631 of the `table` pairs held back, the other steps found 201 of these functions again, 198 of them
rightly; so about one in seventy of the `unit` and `calls` pairs may be wrong. Look at `homm4 mac calls` first; if the rest of the
function does not agree, the pair is the finding.
