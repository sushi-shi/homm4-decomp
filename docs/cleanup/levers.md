# Flagged levers

A lever is source that steers Visual C++ 6 to an exact match and that nobody would have written so: an invented block or helper
that nothing else shows, a dummy statement. The project accepts a lever only for a function that it makes exactly 100%, and
only after the search for the natural source has ended without a proven answer. Each one carries a comment above the function
that says what it does and what is really known:

    // FLAGGED FOR CLEANUP (accepted for 100%): ...
    VA(0x00401450, 0x20b)
    static std::string insert_commas(int n)

The row begins with the address and the name of the function under the flag, and then its unit: `0x00401450` `insert_commas`.
If the lever makes other functions exact than the one it stands in, the third column names them with their addresses, and
README counts those. What has no claim, such as an inline function in a header, has a row with its name alone.
`homm4 debt` counts the flags as `flagged` and `homm4 debt --sites flagged` lists them; it and `homm4 build --fast` name a flag
without a row and a row without a flag.

Braces round a single statement, a closing `return;` or parentheses are no lever: a developer could have written them. Such a
form has no row here. The comment above the function begins with `// Chosen for the match, not proven: ` and names it, and
`homm4 debt --sites "chosen form"` lists them all.

A lever never replaces a proven name, call, declaration or order, and no other function may fall for it. It is a placeholder:
once the whole executable matches, the work goes on here, and a row goes away when the real source is found.

| Function | Unit | What the lever is | What is known |
| --- | --- | --- | --- |
| `0x0089bf40` `t_town::read` | `town` | braces round the fifteen single statements that are arms of an `if` with `else`: 30 tuples | the original costs 29 to 34 tuples more than without them, in the first release (1.0) too. The debug build has our calls and distances, so what is missing leaves no trace there either. `erase` of the prisoners, `0x008a17e0`, comes with it |
| `0x00577b00` `t_battlefield::mark_gate` | `battlefield` | the braces of the inner loop, as in `gate_is_blocked`: 2 tuples. `open_gate` `0x00577ba0` and `check_gate_close` `0x00577c30` are exact by it | both callers call it in every release and in the debug build, so it costs 175 or more; the text without the braces costs 174. Twelve forms are enough, and nothing tells them apart |
| `0x005f4660` `t_combat_creature::append_handler` | `combat_creature` | the closing `return;` | at the end of the original stands a second destructor of the parameter `handler` that nothing reaches, in version 1.0 too, as if the function had a second exit |
| `0x0068f1f0` `t_dialog_caravan_creation::update_text_and_creators` | `dialog_caravan_creation` | braces round the twelve single statements that set the text of a purchase: 24 tuples | the original costs 17 to 57 tuples more than without them, and the first release bears up to 47. Without `can_act()` the text is equal to the debug build in every byte |
