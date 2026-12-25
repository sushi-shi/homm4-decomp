# Flagged levers

A lever is source that steers Visual C++ 6 to an exact match and that nobody would have written so: an invented block or helper
that nothing else shows, a dummy statement. The project accepts a lever only for a function that it makes exactly 100%, and
only after the search for the natural source has ended without a proven answer. Each one carries a comment above the function
that says what it does and what is really known:

    // FLAGGED FOR CLEANUP (accepted for 100%): ...
    VA(0x00401450, 0x20b)
    static std::string insert_commas(int n)

The row begins with the address and the name of the function under the flag, and then its unit: `0x00401450` `insert_commas`.
If the lever makes other functions exact as well, the third column names them with their addresses, and README counts them too.
What has no claim, such as an inline function in a header, has a row with its name alone. The flag of a function that LINK dropped
says `(a placeholder)`, and its row begins with `none in Complete:`.
`homm4 debt` counts the flags as `flagged` and `homm4 debt --sites flagged` lists them; it and `homm4 build --fast` name a flag
without a row and a row without a flag.

Braces round a single statement, a closing `return;` or parentheses are no lever: a developer could have written them. Such a
form has no row here. The comment above the function begins with `// Chosen for the match, not proven: ` and names it, and
`homm4 debt --sites "chosen form"` lists them all.

A lever never replaces a proven name, call, declaration or order, and no other function may fall for it. It is a placeholder:
once the whole executable matches, the work goes on here, and a row goes away when the real source is found.

| Function | Unit | What the lever is | What is known |
| --- | --- | --- | --- |
| `0x0047b720` `t_adventure_ai::do_turn` | `adventure_ai` | a block under `if (false)` in front of `start_turn()`, with five calls that only have the right cost: about 67 tuples. The end of the static mark, `0x0047bd00`, comes with it | the original costs 62 to 74 tuples and has 19 lines more there. The debug build has four calls more behind the first `m_log.flush()` and one behind the second. None of them has a name |
| none in Complete: `t_bink_wrapper::write` | `bink_wrapper` | the whole body: a function that reads the film's file and writes it out. LINK drops it, as it dropped the original | proven: the name and the parameter; 0x257 bytes and 13 calls at 49 90 96 c2 e3 f2 133 195 1b5 1dd 1fa 22e 24d in the debug build; `"rb"` among the data of this source at `0x00a5abe8`; that it names `ftell` and then `fread`, first of all units. `c_str` as the argument of `fopen` fits 90 and 96. The end fits more than 0x80 bytes of locals, one string that is destroyed there and a call through a pointer, which can be `BinkGetSummary` but nothing of KERNEL32. It has no `t_owned_array<char>`: the debug build's first one stands in `compressed_filter`. No form that just reads the file and writes it fits: 39 bytes stand behind `fopen`, where the test and the return take 26 to 38 in steps of 3. Nobody runs it: it puts 123,064 bytes of `.data` at their place, and the objects of the runtime into their order |
| `0x006e48e0` `t_network_setup::process_message` | `dialog_network_setup` | two inline functions of ours, `add_player` (37) and `set_alignment` (72), beside ordinary forms (24 to 28) | at the difficulty 132 to 176 of the budget are gone that a text without them has left. No helper that other units share can cost more, and with dead statements in their place all bytes are equal, too. No version and not the Mac shows what it is |
