#include "Gestures.hpp"

#include <Geode/Geode.hpp>
#include <algorithm>

using namespace geode::prelude;

namespace tg {

    namespace {
        std::vector<Gesture> s_list;
        bool s_loaded = false;

        std::vector<std::string> split(std::string const& text, char sep) {
            std::vector<std::string> parts;
            std::string current;
            for (char c : text) {
                if (c == sep) {
                    parts.push_back(current);
                    current.clear();
                }
                else {
                    current.push_back(c);
                }
            }
            parts.push_back(current);
            return parts;
        }

        // One gesture per ';', fields separated by ',' (all integers, no locale issues)
        std::string encode(std::vector<Gesture> const& list) {
            std::string out;
            for (auto const& g : list) {
                out += fmt::format(
                    "{},{},{},{},{},{},{},{},{},{},{},{};",
                    g.enabled ? 1 : 0, static_cast<int>(g.type), static_cast<int>(g.dir),
                    static_cast<int>(g.action), g.blockJump ? 1 : 0,
                    g.x, g.y, g.w, g.h, g.minDist, g.maxTimeMs, 0
                );
            }
            return out;
        }

        std::vector<Gesture> decode(std::string const& data) {
            std::vector<Gesture> out;
            for (auto const& line : split(data, ';')) {
                if (line.empty()) continue;
                auto f = split(line, ',');
                if (f.size() < 11) continue;
                try {
                    Gesture g;
                    g.enabled = std::stoi(f[0]) != 0;
                    g.type = static_cast<Type>(std::clamp(std::stoi(f[1]), 0, 2));
                    g.dir = static_cast<Dir>(std::clamp(std::stoi(f[2]), 0, 3));
                    g.action = static_cast<Action>(std::clamp(std::stoi(f[3]), 0, kActionCount - 1));
                    g.blockJump = std::stoi(f[4]) != 0;
                    g.x = std::clamp(std::stoi(f[5]), 0, 95);
                    g.y = std::clamp(std::stoi(f[6]), 0, 95);
                    g.w = std::clamp(std::stoi(f[7]), 5, 100 - g.x);
                    g.h = std::clamp(std::stoi(f[8]), 5, 100 - g.y);
                    g.minDist = std::clamp(std::stoi(f[9]), 20, 300);
                    g.maxTimeMs = std::clamp(std::stoi(f[10]), 100, 2000);
                    out.push_back(g);
                }
                catch (...) {
                    // skip a broken entry
                }
            }
            return out;
        }

        std::string defaultData() {
            std::vector<Gesture> defaults;

            Gesture up = makeDefault(Type::Swipe);
            up.dir = Dir::Up;
            up.action = Action::Pause;
            defaults.push_back(up);

            Gesture down = makeDefault(Type::Swipe);
            down.dir = Dir::Down;
            down.action = Action::Restart;
            defaults.push_back(down);

            return encode(defaults);
        }
    }

    Gesture makeDefault(Type type) {
        Gesture g;
        g.type = type;
        switch (type) {
            case Type::Swipe:
                g.dir = Dir::Up;
                g.action = Action::Pause;
                g.x = 0; g.y = 0; g.w = 35; g.h = 100;
                break;
            case Type::Tap:
                g.action = Action::Pause;
                g.x = 0; g.y = 80; g.w = 15; g.h = 20;
                g.maxTimeMs = 300;
                break;
            case Type::Zone:
                g.action = Action::Pause;
                g.x = 85; g.y = 80; g.w = 15; g.h = 20;
                break;
        }
        return g;
    }

    std::vector<Gesture>& gestures() {
        if (!s_loaded) {
            s_loaded = true;
            auto data = Mod::get()->getSavedValue<std::string>("gestures", defaultData());
            s_list = decode(data);
        }
        return s_list;
    }

    void saveGestures() {
        Mod::get()->setSavedValue<std::string>("gestures", encode(s_list));
    }

    char const* typeName(Type type) {
        switch (type) {
            case Type::Swipe: return "Swipe";
            case Type::Tap: return "Tap";
            case Type::Zone: return "Zone";
        }
        return "?";
    }

    char const* dirName(Dir dir) {
        switch (dir) {
            case Dir::Up: return "Up";
            case Dir::Down: return "Down";
            case Dir::Left: return "Left";
            case Dir::Right: return "Right";
        }
        return "?";
    }

    char const* actionName(Action action) {
        switch (action) {
            case Action::Pause: return "Pause";
            case Action::Restart: return "Restart";
            case Action::RestartFull: return "Restart (full)";
            case Action::TogglePractice: return "Practice mode";
            case Action::PlaceCheckpoint: return "+ Checkpoint";
            case Action::RemoveCheckpoint: return "- Checkpoint";
            case Action::ExitLevel: return "Exit level";
        }
        return "?";
    }
}
