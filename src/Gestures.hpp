#pragma once

#include <string>
#include <vector>

// Data model + persistence for the gestures configured in the editor.
namespace tg {

    enum class Type : int { Swipe = 0, Tap = 1, Zone = 2 };
    enum class Dir : int { Up = 0, Down = 1, Left = 2, Right = 3 };
    enum class Action : int {
        Pause = 0,
        Restart,
        RestartFull,
        TogglePractice,
        PlaceCheckpoint,
        RemoveCheckpoint,
        ExitLevel
    };
    constexpr int kActionCount = 7;

    struct Gesture {
        bool enabled = true;
        Type type = Type::Swipe;
        Dir dir = Dir::Up;               // swipes only
        Action action = Action::Pause; // first action; retained for legacy settings compatibility
        std::vector<Action> actions = { Action::Pause };
        bool blockJump = true;           // swallow touches that start in the zone
        // Zone in percent of the screen, origin = bottom-left corner
        int x = 0;
        int y = 0;
        int w = 35;
        int h = 100;
        int minDist = 80;                // swipes: minimal distance in GD units
        int maxTimeMs = 500;             // swipes/taps: maximal duration
    };

    // Lazily loaded cache of the saved gestures. Edit it, then call saveGestures().
    std::vector<Gesture>& gestures();
    void saveGestures();

    Gesture makeDefault(Type type);

    char const* typeName(Type type);
    char const* dirName(Dir dir);
    char const* actionName(Action action);
}
