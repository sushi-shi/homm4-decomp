# Equal ends, shared exits, and the function before

Two blocks that end alike can share the end: one of them jumps into the other. And a short block that ends with a return
can be copied to the jumps that go there. The second pass does both, late, in the passes over jumps, and decides by bytes.
`homm4 vc6 flow TARGET` shows the decisions for one function; `homm4 vc6 check` works out every one of them from these rules
and compares it with what the compiler did. Names in `code style` are places of `config/vc6/names.tsv`.

## The function before decides

The bytes of an instruction come from the encoder, and a slot of the frame takes three bytes as `[ebp+x]` and four as
`[esp+x]`. Which of the two the encoder writes stands in `frameByEsp` and `slotsByEsp`. The compiler sets them for a function
just before it writes it (`frameAddressed`), **after** the passes over jumps. So these passes measure each function
with the frame of the function that was compiled before it:

| Frame of the function before | A slot of the frame counts as |
|---|---|
| by ESP: nearly every function, small ones without any slot too | `[esp+x]`, 4 bytes |
| by EBP: a function with a `try` block | `[ebp+x]`, 3 bytes |
| the function before is a thunk (`` `adjustor' ``, `` `vcall' ``), or there is none: the first of the unit | `[ebp+x]`, 3 bytes |

The limit is 20 bytes, so an end or an exit near it comes out one way or the other. This is the only thing that these
passes take from another function: no number of a label or symbol, no order in a list and no address enters.

The exit of a function with exception states is such a case, `pop` of up to four registers, `mov ecx,[frame]`, `mov fs:[0],ecx`,
`add esp,n`, `ret n`: 20 bytes after a frame by EBP, 21 after one by ESP.

**When `homm4 vc6 flow` says that the other frame gives the original's code**, the source of the function is right. Look for what
stands before it:

- a function that our unit lacks. An initializer of a constant is one, and has a frame by ESP: `read` at `0x0042cfc0` is exact
  only behind the initializer of `k_tile_size`;
- the order in which the compiler takes the functions. After each function it takes, of those that are needed and not yet
  compiled, the one whose tuples stand first in `ex`. An ordinary function is needed from the start, an inline or
  static one as soon as a compiled function refers to it. So an inline function of a header comes right behind the first
  function that calls it: its tuples stand before those of every function that is still open.
  The functions of a precompiled header keep the places that they had in the compile with `/Yc`, and the places of the
  unit's own functions begin at 0 as well. So one of the header can have to wait until the unit's own functions with lower
  places are done. The copy constructor at `0x0063afa0` is exact only that way: `runtime_error(string const &)` stands at
  0x332A in our `.pch` and the constructor at 0x4EF in its unit, so no function of `<stdexcept>` and `<locale>`
  comes between it and the constructor with a `try` block that throws it.

**The same order says which calls can throw.** Once a function is compiled, the compiler knows whether it can throw. A caller that
it takes later notes no exception state for a call that cannot. So one `mov byte ptr [esp+x], n` too many or too few in
front of a call of `std::string::_Tidy` or of a constructor is a question of order: was that function compiled before
the caller?

- The members of a template stand in rounds: those that the ordinary functions use, then those that these use, and so on. In one
  round the bodies inside their class come first and those behind it last. A body inside the class was compiled
  before `_Tidy` where the original's came after it: `t_complex_scriptable_properties_events_page` of the editor, 0x538de0.
- In one round and place the classes stand in the order in which a member of each was first used. A structure that a header
  defines, with its constructor, is such a use. In the editor's edit_army it puts `t_static_vector`, 0x508ae0, before the
  functions of the page, where `sizeof` changes nothing.

## Two jumps to one label

`jumpsToLabel` compares the ends of all blocks that jump to one label without a condition. The first jump in the label's
list of references stands still, and each later one is compared with it; then the next stands still. For two jumps A
(the later one) and B:

1. Going back from both, instructions are counted while they are equal (`sameInstruction`: opcode, type and all operands,
   registers included). None: nothing happens.
2. The whole block of A is equal, so that a jump or a return stands in front of its equal end: A's end goes, and A
   jumps to the end of B. Any size.
3. The whole block of B is equal: the same with the roles exchanged, and all pairs of the label are compared again.
4. Otherwise a jump has to be paid for. The bytes of the equal instructions and of the jump are added up, up to the
   instruction that reaches 20, and then the larger of the two amounts that A and B carry from earlier joins. More than 20
   bytes: A's end goes. B then carries these bytes and those it carried before, at least 20: the next join with B is easier.
   So what B carries more than doubles with each join. The compiler keeps it in 16 bits without a sign and drops the rest: in
   `check_spell` of `can_cast` one jump carries 35,808 bytes after 11 joins and 6,092 after the twelfth. Where the rest is
   small, the next join is as hard as the first.
5. With 20 bytes or less nothing happens, unless there is an unconditional jump among the equal instructions. Then the
   part behind it is joined.

Without `/Ot` (`#pragma optimize("s", on)`) rule 4 always joins.

When this did nothing for a label, and no code falls into the label, equal ends of any size are put in front of it
(`unenteredPairTest`), and both jumps go. In our units no pair got that far with an equal end.

## A jump and the code in front of its label

`mergeFallIntoLabel` compares the end of a block that jumps to a label with the code that falls into the label. One equal
instruction is enough: the end goes and the jump goes to the place in front of the equal code. With `/Ot` the comparison
stops at a conditional jump.

An example, `homm4 vc6 flow 0x0042cfc0`. The two ends are the destructor of an array of strings and the jump to the head of
the loop, once for `continue` and once for the end of the loop's body:

```
  jump of line 53: 4 equal instructions in front of it and of the jump of line 57, 22 bytes with what was joined before,
  joined    <-- 19 bytes after a frame by EBP, 22 after one by ESP
```

## The block that a jump goes to

After the frame is written out, and with it the epilogue, `copyExits` goes through the unconditional jumps in the order of the code.
The block behind the label of a jump is looked at when it ends in a return or in an unconditional jump that does not go
back to the label:

1. An unconditional jump stands in front of the label, so that nothing falls into it (a return there does not count), and
   the block has no other label inside: the whole block moves to the jump. In our units the earlier passes left none.
2. Otherwise, when the instructions of the block have 20 bytes or less in all (2 without `/Ot`), it is copied in place of
   the jump.

This is why a function has several epilogues: each `return` jumps to the one at the end, and the copy replaces the jump.

## A flag behind a loop

A comparison whose result is known on one way into it is taken out there. So a flag that a loop sets in front of `break`, and that is
tested right behind the loop, leaves no trace: the jump goes straight to where the test would lead.

    bool is_past_last = false;
    for (...)
    {
        for (...)
            if (index >= count) { is_past_last = true; break; }     the original jumps from here out of both loops
        if (is_past_last)
            break;
    }

A single exit from nested loops is therefore no sign of a `goto`. A `return` there gives each object with a destructor a second
end, `0x0041c0d0` of the editor. A test of the counter behind the loop is taken out only on the way that the loop's own test has just decided.

## Not covered

The other passes over jumps do not measure anything, so the function before cannot change them: jumps to jumps, comparisons
whose result is known, a jump over a jump, instructions in front of both a jump and its label that differ only in an
operand, and blocks that `copyExits` moves before it copies. `homm4 vc6 flow` does not show them.
