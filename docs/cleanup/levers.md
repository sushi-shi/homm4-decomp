# Flagged levers

A lever is source that steers Visual C++ 6 to an exact match without being a recovered fact: braces round a single statement, a
closing `return;`, a helper of ours that nothing else shows. The project accepts a lever only for a function that it makes
exactly 100%, and only after the search for the natural source has ended without a proven answer. Each one carries a comment
above the function that says what it does and what is really known:

    // FLAGGED FOR CLEANUP (accepted for 100%): ...

A lever never replaces a proven name, call, declaration or order, and no other function may fall for it. It is a placeholder:
once the whole executable matches, the work goes on here, and a row goes away when the real source is found.

| Function | Unit | What the lever is | What is known |
| --- | --- | --- | --- |
