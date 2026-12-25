# Flagged levers

A lever is source that steers Visual C++ 6 to an exact match without being a recovered fact: braces round a single statement, a
closing `return;`, a helper of ours that nothing else shows. The project accepts a lever only for a function that it makes
exactly 100%, and only after the search for the natural source has ended without a proven answer. Each one carries a comment
above the function that says what it does and what is really known:

    // FLAGGED FOR CLEANUP (accepted for 100%): ...
    VA(0x00401450, 0x20b)
    static std::string insert_commas(int n)

The row begins with the address and the name of the function under the flag, and then its unit: `0x00401450` `insert_commas`.
If the lever stands in another function than the one that it makes exact, the third column says which one that is. What has no
claim, such as an inline function in a header, has a row with its name alone. `homm4 debt` counts the flags as `flagged` and
`homm4 debt --sites flagged` lists them; it and `homm4 build --fast` name a flag without a row and a row without a flag.

A lever never replaces a proven name, call, declaration or order, and no other function may fall for it. It is a placeholder:
once the whole executable matches, the work goes on here, and a row goes away when the real source is found.

| Function | Unit | What the lever is | What is known |
| --- | --- | --- | --- |
