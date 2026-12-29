# Reading Heroes IV Complete

These notes follow the English Complete 3.0 for Windows.

| Question | Where to start |
| --- | --- |
| Which mistakes does the original game make? | [Errors in the original game](bugs.md) |
| Which of them can this branch fix? | [Optional fixes](optional-fixes.md) |
| How do heroes get their class and their skills? | [How a hero grows](heroes.md) |
| What does a place on the map give, to whom, and how often? | [What the places on the map give](places.md) |
| How fast do creatures and money grow? | [What a town brings, and what it costs](towns.md) |
| How does the computer decide, and why does it leave a bank alone? | [How the computer plays, and what goes wrong](computer-players.md) |
| What is different in quick combat? | [Quick combat, and what it leaves out](quick-combat.md) |
| Which texts of skills, artifacts and spells are wrong? | [What the texts promise and what the game does](texts-and-effects.md) |
| What does the screen keep from one player to the next? | [What stays when the turn passes](turn-change.md) |
| What was planned and never came, and what is never shown? | [Cheats, hidden things and cut features](cut-features.md) |
| Which older texts, sounds and pictures are left in the files? | [What the archives still remember](old-members.md) |
| What did the add-ons change in the rules and the program? | [What changed since the first release](versions.md) |
| Which code is older than Heroes IV? | [What Heroes IV took from Heroes III](heroes3.md) |
| How large can a map, an army or a number be? | [Limits of the engine](engine-limits.md) |
| How do I make a map or a campaign, and what does the editor open and save? | [The campaign editor](campaign-editor.md) |
| How are the integers named, and how does a branch with `long` come in? | [Integer types](integer-types.md) |
| Where does a map or a saved game keep something? | [File formats](formats/README.md) |
| Which heroes and artifacts come into the next map of a campaign? | [From one scenario to the next](formats/campaigns.md) |
| What do the computers of a network game send each other? | [Messages of the network game](formats/network.md) |

The [project README](../README.md) covers building and running the game and the editor.

## Marks in the source

| A comment that starts with | says |
| --- | --- |
| `Retail bug:` | The original does this, although it is wrong. |
| `Never called`, `Never read`, `Unreachable`, `Unused`, `Redundant` | The original has this code or data, but the game does not use it. |
| `Debug only` | Only a build with `_DEBUG` has it. |
| `Ours, not proven` | Without this form the compiler writes other code than the original has. How it really was written is not known. |
| `A placeholder:` | Something of the original is missing here, and this only stands in its place. |

A number in a `#line` belongs to the function behind it: the original keeps
it in a text for its developers.
