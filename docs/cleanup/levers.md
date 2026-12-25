# Flagged levers

A lever is source that steers Visual C++ 6 to an exact match and that nobody would have written so: an invented block or helper
that nothing else shows, a dummy statement. Braces round a single statement, a closing `return;` or parentheses are none: a
developer could have written them, and the note at the function says that the form is chosen and not proven. The project accepts a lever only for a function that it makes
exactly 100%, and only after the search for the natural source has ended without a proven answer. Each one carries a comment
above the function that says what it does and what is really known:

    // FLAGGED FOR CLEANUP (accepted for 100%): ...

A lever never replaces a proven name, call, declaration or order, and no other function may fall for it. It is a placeholder:
once the whole executable matches, the work goes on here, and a row goes away when the real source is found.

| Function | Unit | What the lever is | What is known |
| --- | --- | --- | --- |
| `0x0047b720` `t_adventure_ai::do_turn` | `adventure_ai` | a block under `if (false)` in front of `start_turn()`, with five calls that only have the right cost: about 67 tuples. The end of the static mark, `0x0047bd00`, comes with it | the original costs 62 to 74 tuples and has 19 lines more there. The debug build has four calls more behind the first `m_log.flush()` and one behind the second. None of them has a name |
| `0x006e48e0` `t_network_setup::process_message` | `dialog_network_setup` | two inline functions of ours, `add_player` (37) and `set_alignment` (72), beside ordinary forms (24 to 28) | at the difficulty 132 to 176 of the budget are gone that a text without them has left. No helper that other units share can cost more, and with dead statements in their place all bytes are equal, too. No version and not the Mac shows what it is |
