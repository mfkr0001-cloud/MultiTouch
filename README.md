# Touch Gestures

A Geometry Dash / Geode mod for configuring touch gestures in levels.

## Features

- **Swipe, Tap and Zone** triggers.
- Configure multiple actions for one gesture. Actions run in the order shown in the editor.
- Add up to 7 actions to a gesture, select each action with the Action row, and use **+ Action** / **- Action** to manage the sequence.
- Configure each gesture's screen area, swipe direction, minimum swipe distance, trigger time and jump blocking.
- Optional translucent zone overlay for setup.
- Existing saved single-action gestures are migrated automatically.

## Settings

- **Enable gestures** — master switch.
- **Edit gestures** — opens the gesture editor.
- **Show zones in level** — displays enabled gesture zones when a level starts.
- **Cooldown** — minimum delay between separate gesture activations. A multi-action sequence is treated as one activation.

## Editor

Use the arrow buttons to select a gesture. **+ Add** creates a Swipe, Tap or Zone. **Delete** removes the selected gesture.

The **Action** row selects and edits the currently selected action. Use **+ Action** to append another action and **- Action** to remove the selected action (at least one action is always kept). Use the row's +/- buttons to change the selected action type.

Zone coordinates are percentages of the screen, measured from the bottom-left corner.

## Compatibility

- Geometry Dash 2.2091
- Geode SDK 6.1.0
- C++23

Builds are provided by the GitHub Actions multi-platform workflow. Test the resulting package on each target platform before publishing.
