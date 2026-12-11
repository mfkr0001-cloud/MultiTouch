#include <Geode/Geode.hpp>
#include <Geode/modify/UILayer.hpp>

#include <chrono>
#include <cmath>
#include <unordered_map>

#include "Gestures.hpp"
#include "GestureEditor.hpp"

using namespace geode::prelude;

namespace {
    double nowSec() {
        using namespace std::chrono;
        return duration<double>(steady_clock::now().time_since_epoch()).count();
    }

    // Is the point (GL coordinates) inside the gesture's zone?
    bool inZone(tg::Gesture const& g, CCPoint p) {
        auto size = CCDirector::sharedDirector()->getWinSize();
        float left = size.width * g.x / 100.f;
        float bottom = size.height * g.y / 100.f;
        float right = left + size.width * g.w / 100.f;
        float top = bottom + size.height * g.h / 100.f;
        return p.x >= left && p.x <= right && p.y >= bottom && p.y <= top;
    }

    struct Track {
        CCPoint start;
        double t0 = 0.0;
        bool swallowed = false;
    };
}

// ---- Settings button -> opens the editor
$on_mod(Loaded) {
    ButtonSettingPressedEventV3(Mod::get(), "edit-gestures").listen([](auto buttonKey) {
        if (buttonKey == "open-editor") {
            if (auto editor = GestureEditor::create()) {
                editor->show();
            }
        }
    }).leak();
}

class $modify(TGUILayer, UILayer) {
    struct Fields {
        std::unordered_map<int, Track> tracks;
        double lastFire = -100.0;
    };

    // Optional overlay that shows the gesture zones inside a level
    bool init(GJBaseGameLayer* layer) {
        if (!UILayer::init(layer)) return false;

        if (!typeinfo_cast<PlayLayer*>(layer)) return true;
        if (!Mod::get()->getSettingValue<bool>("show-zones")) return true;
        if (!Mod::get()->getSettingValue<bool>("gestures-enabled")) return true;

        auto size = CCDirector::sharedDirector()->getWinSize();
        for (auto const& g : tg::gestures()) {
            if (!g.enabled) continue;

            ccColor4B color = ccc4(255, 160, 50, 60);
            if (g.type == tg::Type::Swipe) color = ccc4(70, 150, 255, 60);
            if (g.type == tg::Type::Tap) color = ccc4(80, 220, 120, 60);

            auto rect = CCLayerColor::create(
                color, size.width * g.w / 100.f, size.height * g.h / 100.f
            );
            rect->setPosition({size.width * g.x / 100.f, size.height * g.y / 100.f});
            this->addChild(rect, 1000);
        }
        return true;
    }

    void doAction(tg::Action action) {
        auto pl = PlayLayer::get();
        if (!pl) return;

        switch (action) {
            case tg::Action::Pause:
                pl->pauseGame(false);
                break;
            case tg::Action::Restart:
                pl->resetLevel();
                break;
            case tg::Action::RestartFull:
                pl->resetLevelFromStart();
                break;
            case tg::Action::TogglePractice:
                pl->togglePracticeMode(!pl->m_isPracticeMode);
                break;
            case tg::Action::PlaceCheckpoint:
                if (pl->m_isPracticeMode) this->onCheck(nullptr);
                break;
            case tg::Action::RemoveCheckpoint:
                if (pl->m_isPracticeMode) this->onDeleteCheck(nullptr);
                break;
            case tg::Action::ExitLevel:
                pl->onQuit();
                break;
        }
    }

    // Respects the cooldown, then runs the action
    void fireActions(std::vector<tg::Action> const& actions) {
        if (actions.empty()) return;
        double now = nowSec();
        double cooldown = Mod::get()->getSettingValue<double>("cooldown");
        if (now - m_fields->lastFire < cooldown) return;
        m_fields->lastFire = now;
        // Run the configured sequence as one activation; cooldown applies to the
        // whole gesture, not to each individual action in that sequence.
        for (auto action : actions) {
            if (!PlayLayer::get()) break;
            this->doAction(action);
        }
    }

    void fireGesture(tg::Gesture const& gesture) {
        if (!gesture.actions.empty()) {
            this->fireActions(gesture.actions);
        }
        else {
            this->fireActions({gesture.action});
        }
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent* event) {
        auto pl = PlayLayer::get();
        if (!pl || !Mod::get()->getSettingValue<bool>("gestures-enabled")) {
            return UILayer::ccTouchBegan(touch, event);
        }

        auto pos = touch->getLocation();

        bool matched = false;
        bool swallow = false;
        std::vector<tg::Action> instant;
        for (auto const& g : tg::gestures()) {
            if (!g.enabled || !inZone(g, pos)) continue;
            matched = true;
            if (g.blockJump) swallow = true;
            if (g.type == tg::Type::Zone) {
                if (!g.actions.empty()) {
                    instant.insert(instant.end(), g.actions.begin(), g.actions.end());
                }
                else {
                    instant.push_back(g.action);
                }
            }
        }

        if (!matched) {
            return UILayer::ccTouchBegan(touch, event);
        }

        // A gesture that blocks the jump eats the touch completely.
        bool claimed = true;
        if (!swallow) {
            claimed = UILayer::ccTouchBegan(touch, event);
        }
        if (claimed) {
            Track track;
            track.start = pos;
            track.t0 = nowSec();
            track.swallowed = swallow;
            m_fields->tracks[touch->getID()] = track;
        }

        // Zones activate as soon as they are touched
        if (claimed) {
            this->fireActions(instant);
        }
        return claimed;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent* event) {
        auto it = m_fields->tracks.find(touch->getID());
        if (it != m_fields->tracks.end() && it->second.swallowed) return;
        UILayer::ccTouchMoved(touch, event);
    }

    void ccTouchCancelled(CCTouch* touch, CCEvent* event) {
        auto it = m_fields->tracks.find(touch->getID());
        if (it == m_fields->tracks.end()) {
            UILayer::ccTouchCancelled(touch, event);
            return;
        }
        bool swallowed = it->second.swallowed;
        m_fields->tracks.erase(it);
        if (!swallowed) UILayer::ccTouchCancelled(touch, event);
    }

    void ccTouchEnded(CCTouch* touch, CCEvent* event) {
        auto it = m_fields->tracks.find(touch->getID());
        if (it == m_fields->tracks.end()) {
            UILayer::ccTouchEnded(touch, event);
            return;
        }

        Track track = it->second;
        m_fields->tracks.erase(it);

        // Let the game release the jump first if it ever saw this touch
        if (!track.swallowed) {
            UILayer::ccTouchEnded(touch, event);
        }

        if (!PlayLayer::get()) return;

        auto end = touch->getLocation();
        float dx = end.x - track.start.x;
        float dy = end.y - track.start.y;
        float dist = std::sqrt(dx * dx + dy * dy);
        double elapsedMs = (nowSec() - track.t0) * 1000.0;

        // Direction of the swipe, dominant axis wins
        tg::Dir dir;
        if (std::abs(dx) > std::abs(dy)) {
            dir = dx > 0.f ? tg::Dir::Right : tg::Dir::Left;
        }
        else {
            dir = dy > 0.f ? tg::Dir::Up : tg::Dir::Down;
        }

        for (auto const& g : tg::gestures()) {
            if (!g.enabled || !inZone(g, track.start)) continue;
            if (elapsedMs > g.maxTimeMs) continue;

            bool matchedGesture = false;
            if (g.type == tg::Type::Swipe) {
                matchedGesture = dist >= g.minDist && dir == g.dir;
            }
            else if (g.type == tg::Type::Tap) {
                matchedGesture = dist < 20.f;
            }

            if (matchedGesture) {
                this->fireGesture(g);
                return;
            }
        }
    }
};
