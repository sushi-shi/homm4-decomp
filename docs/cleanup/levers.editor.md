# Campaign editor levers

See [match-only forms](editor.md#match-only-forms) for the alternatives tried and [the game table](levers.md) for the format.

| Function | Unit | What the lever is | What is known |
| --- | --- | --- | --- |
| `t_names` | `editor_scenario_cut_scene_info` | A bound check keeps the string copy out of line in `0x0058b720` and `0x0058bac0`. | The count specialization ends the recursion. The table constructors never reach the throw. |
