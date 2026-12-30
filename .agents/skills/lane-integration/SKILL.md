---
name: lane-integration
description: Integrate parallel HoMM4 matching lanes while preserving proven source and the banked MAX scores. Use for reviewing, rebasing or merging branches.
---

# Integrate a matching lane

Read `AGENTS.md` and the active branch's worktree status first. Each lane keeps its
own build directory. A lane commits source, never `config/match_baseline.tsv` or
the scores in `docs/scores.md`: those have one writer, `homm4 status update`.

Before the merge, read the lane's changes against these questions:

- Does a proven name, call, type or order change for a score? Then it goes back.
- Is there an extra brace, a cast, a pragma, `volatile` or a statement that does
  nothing? `homm4 build --fast` prints the places that nobody has reviewed.
- Does each new file that the sources include belong to the commit?
- Does a header change move other functions? Compare their code, not only the scores.

Merge without rewriting the lane's commits. Resolve a conflict in the source from
the evidence in the comments of both sides. If two forms of one function meet, build
both and keep the one that more witnesses support: retail, the debug build,
the Chinese edition, the Mac version.

The tables that several lanes extend conflict most: `config/inlines/read/`,
`config/inlines/lost.tsv`, `config/reviews/` and `config/retail/names.tsv`. Keep the
rows of both sides. For one function in `config/inlines/read/` take the row whose
hash fits the merged source, or read the function again with
`homm4 sema inlines <function> --read --note ...`.

After the merge, build the units that the merge touched with
`homm4 build --fast <unit>`. Before an upload run the checks in
[The order of the work](../../../AGENTS.md#the-order-of-the-work).
`homm4 debug-map --renew` in the main checkout brings the shared debug objects up to
date. `homm4 status update` banks the scores. It needs
a complete and fresh build, and refuses while a source is newer.

If a function fell because a header has a name more or fewer, run `homm4 names-in-front --write`, for the
campaign editor `homm4 --image editor names-in-front --write`: the compiler is told the number, and
the name stays. After it the exact links are measured again.

A function that fell without a change of its own text keeps its MAX. That is no
reason to refuse a lane. Report it only if MAX falls.
