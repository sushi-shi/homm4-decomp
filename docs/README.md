# Documentation

Start with [Getting started](../README.md#getting-started) and
[Working on a function](../README.md#working-on-a-function). The [match scores](scores.md) have a page of their own, and the scores
of each function are in [config/match_baseline.tsv](../config/match_baseline.tsv).

## Matching

- [Matching one function](matching/README.md)
- [The second target](matching/second-target.md), the same source from another compiler
- [The Mac program](matching/mac-program.md), helpers that it still calls
- [Naming conventions](matching/naming.md)
- [VC6 compiler reference](vc6/README.md): the [inliner](vc6/inliner.md), [source that leaves no code and still costs](vc6/invisible-cost.md), [control flow](vc6/control-flow.md),
  [registers](vc6/regalloc.md), [what stands in front](vc6/counters.md) and the [state oracle](vc6/state-oracle.md)

## Formats and oracles

- [File formats](formats/README.md): which file leads to which page, and how the readers are checked. Each page draws the bytes:
  - [Archives](formats/archives.md), [tables and texts](formats/tables.md), [sounds, music and films](formats/sounds.md)
  - [Pictures and fonts](formats/images.md), [animations and objects](formats/sprites.md), [ground](formats/terrain.md)
  - [Models of creatures and heroes](formats/actors.md), [battlefields](formats/battlefield.md)
  - [Maps](formats/maps.md), [scripts](formats/scripts.md), [from one scenario to the next](formats/campaigns.md)
  - [Saved games](formats/saved-games.md), [messages of the network game](formats/network.md)
  - [Settings, high scores and the editor's files](formats/settings.md)
- [The resource oracle](../tools/README.md) in Rust
- [A map for tests](tooling/test-map.md) and [maps that show errors of the game](tooling/error-maps.md), made by the oracle

## Reconstruction

- [Source cleanup](cleanup/README.md)

## What the code shows about the game

- [Errors that one can meet](research/bugs.md), for players: what one sees, when, and how to try it
- [Quick combat, and what it leaves out](research/quick-combat.md), rule by rule beside a combat by hand
- [What the texts promise and what the game does](research/texts-and-effects.md): skills, artifacts, spells, creatures, buildings, places
- [What a town brings, and what it costs](research/towns.md): growth, money, buildings, caravans
- [What the places on the map give](research/places.md), to whom, how often and at what price
- [How the computer plays, and what goes wrong](research/computer-players.md)
- [Cut features, hidden things and cheats](research/dead-code.md)
- [What the archives still remember](research/old-members.md): older texts, sounds and pictures between the present ones
- [How a hero grows](research/heroes.md): experience, new levels, classes, and what is lost
- [What stays when the turn passes](research/turn-change.md): what the screen keeps from one player to the next
- [Limits of the engine](engine-limits.md): the most of everything, and what happens above it
- [What came from Heroes III](research/ancestry.md), and what only looks like it
- [What the add-ons changed](versions/first-release-to-complete.md) between the first release and Complete

## Tooling and reference

- [Data flow](tooling/data-flow.md) through the tools
- [Images](tooling/images.md): the campaign editor as a second program, `homm4 --image editor`
- [The source branch](tooling/clean-source.md), and how `homm4 clean` makes it
- [The tables in `config`](../config/README.md)
- [Versions of the game](reference/retail-versions.md)
- [The campaign editor](reference/campaign-editor.md): the second program, its objects, sizes and names; [what to match, and in which order](todos/editor.md); [what is open in the tools](todos/editor-image.md)
- [Objects by compiler](reference/linked-objects.md): which libraries our link still lacks
- [The libraries inside the campaign editor](reference/editor-libraries.md): zlib, SmartHeap, MFC, the runtime and the toolkit, stretch by stretch; [what a reconstruction of the toolkit has to make](todos/objective-toolkit.md)
- [The exact link](reference/exact-link.md): our objects with what only chance decided told to LINK, the byte-identical executable
- [The number of names in front](reference/names-in-front.md): what the compiler is told for the few functions that depend on it
- [Vendor dependencies](../vendor/README.md)
- [The Visual C++ 6 project files](reference/vc6-projects.md)
- [Bodies of functions that are not in the source](reference/lost-bodies.md): our reconstructions of dead functions of 2002

## Outstanding work

- [Open functions](todos/open-functions.md)
- [Forms that the debug build of 2002 has otherwise](todos/debug-forms.md)
- [Functions that LINK drops](todos/dropped-functions.md), with what confirms them
- [Leads that nobody followed to the end](todos/leads.md)
- [The order inside the objects](todos/order-of-sections.md): what the exact link has to move, by unit
- [Reconstruction debt](todos/reconstruction_debt.md)
- [Unresolved data fields](todos/unresolved-data-fields.md)
- [The last step of the link](todos/last-step.md): the order inside the units, once everything else is settled

## Where things are

| Folder | Contents |
| --- | --- |
| [src/game](../src/game), [include/game](../include/game) | The game |
| [vendor](../vendor/README.md) | zlib 1.1.3, the library that the game contains and that has public source, and SmartHeap 6.01, reconstructed |
| [config](../config/README.md) | Facts about the program, names, compiler flags and scores |
| [scripts/homm4](../scripts/homm4) | The tools |
| [tools](../tools/README.md) | Readers of the game's files in Rust, and the compiler tools |
| [flake.nix](../flake.nix), [nix](../nix) | The compilers and other programs, with our patches |
