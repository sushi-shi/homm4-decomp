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
| `0x0089bf40` `t_town::read` | `town` | braces round the fifteen single statements that are arms of an `if` with `else`: 30 tuples | the original costs 29 to 34 tuples more than without them, in the first release (1.0) too. The debug build has our calls and distances, so what is missing leaves no trace there either. `erase` of the prisoners, `0x008a17e0`, comes with it |
| `0x00577b00` `t_battlefield::mark_gate` | `battlefield` | the braces of the inner loop, as in `gate_is_blocked`: 2 tuples. `open_gate` `0x00577ba0` and `check_gate_close` `0x00577c30` are exact by it | both callers call it in every release and in the debug build, so it costs 175 or more; the text without the braces costs 174. Twelve forms are enough, and nothing tells them apart |
| `0x005f4660` `t_combat_creature::append_handler` | `combat_creature` | the closing `return;` | at the end of the original stands a second destructor of the parameter `handler` that nothing reaches, in version 1.0 too, as if the function had a second exit |
| `0x0068f1f0` `t_dialog_caravan_creation::update_text_and_creators` | `dialog_caravan_creation` | braces round the twelve single statements that set the text of a purchase: 24 tuples | the original costs 17 to 57 tuples more than without them, and the first release bears up to 47. Without `can_act()` the text is equal to the debug build in every byte |
| none in Complete: `t_bink_wrapper::write` | `bink_wrapper` | the whole body: a function that reads the film's file and writes it out. LINK drops it, as it dropped the original | proven: the name and the parameter; 0x257 bytes and 13 calls at 49 90 96 c2 e3 f2 133 195 1b5 1dd 1fa 22e 24d in the debug build; `"rb"` among the data of this source at `0x00a5abe8`; that it names `ftell` and then `fread`, first of all units. `c_str` as the argument of `fopen` fits 90 and 96. The end fits more than 0x80 bytes of locals, one string that is destroyed there and a call through a pointer, which can be `BinkGetSummary` but nothing of KERNEL32. It has no `t_owned_array<char>`: the debug build's first one stands in `compressed_filter`. No form that just reads the file and writes it fits: 39 bytes stand behind `fopen`, where the test and the return take 26 to 38 in steps of 3. Nobody runs it: it puts 123,064 bytes of `.data` at their place, and the objects of the runtime into their order |
