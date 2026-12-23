# Visual C++ 6 from the inside

The game was built by one compiler, and when a function does not match, the question is often what that compiler
decided and why. `homm4 vc6` answers it from the compiler itself: from the data that its two passes hand over, and
from the running second pass.

```
 config/vc6/builds.toml     which DLLs, by hash
 config/vc6/names.tsv       names of places in them, what they mean, and their address in one build
        |
        |  the DLLs of the toolchains
        v
 homm4 vc6 places  ----->   build/vc6/<compiler>/places.tsv      the address of each name in each build
```

- **No tool holds an address.** It asks for a name, and a name without an address stops it. Documents cite names too;
  `homm4 vc6 disasm NAME` shows the code.
- **An address belongs to one file.** A DLL whose hash is not in `builds.toml` is refused.
- **Constants are read from the DLL**, not copied: a build in which one differs shows it.
- All names and knowledge come from our own copies of the compiler: from their code and from what they do.
  Compiler sources that leaked are no evidence here. Do not look for them, and do not use them.

## Places

`homm4 vc6 places` pairs the instructions of the reference build with those of each other build (the rules are in
`homm4.vc6.match`) and prints what it checked:

- every name has exactly one address, and no two names share one;
- a hook has the same bytes in both builds, except for addresses, and no branch leads into them;
- the internal compiler errors, which name a source file and a line in the DLL, were paired without looking at the
  names: each must stay in its file, and the lines of a file must keep their order.

To name another place, add a row to `names.tsv` with its address in the reference build.
