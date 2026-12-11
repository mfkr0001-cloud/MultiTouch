#include "GestureEditor.hpp"

#include <algorithm>

using namespace geode::prelude;

namespace {
    constexpr float kWidth = 520.f;
    constexpr float kHeight = 300.f;

    // Preview rectangle (bottom-left corner and size) inside the popup
    constexpr float kPrevX = 320.f;
    constexpr float kPrevY = 132.f;
    constexpr float kPrevW = 170.f;
    constexpr float kPrevH = 96.f;

    constexpr int kChooseCancel = 99;

    void setText(CCLabelBMFont* label, std::string const& text, float maxWidth, bool dim) {
        label->setString(text.c_str());
        label->setScale(.4f);
        float width = label->getContentSize().width * .4f;
        if (width > maxWidth && width > 0.f) {
            label->setScale(.4f * maxWidth / width);
        }
        label->setOpacity(dim ? 90 : 255);
    }

    ccColor4B typeColor(tg::Type type) {
        switch (type) {
            case tg::Type::Swipe: return ccc4(70, 150, 255, 190);
            case tg::Type::Tap: return ccc4(80, 220, 120, 190);
            case tg::Type::Zone: return ccc4(255, 160, 50, 190);
        }
        return ccc4(255, 255, 255, 190);
    }
}

GestureEditor* GestureEditor::create() {
    auto ret = new GestureEditor();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool GestureEditor::init() {
    if (!Popup::init(kWidth, kHeight)) return false;

    this->setTitle("Edit gestures");

    // Own menu so the coordinates are simply relative to the popup's bottom-left corner
    m_menu = CCMenu::create();
    m_menu->setPosition({0.f, 0.f});
    m_mainLayer->addChild(m_menu, 10);

    // ---- Navigation row: < 1 / 3 >   [+ Add]   [Delete]
    auto prevSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    prevSpr->setScale(.7f);
    auto prevBtn = CCMenuItemSpriteExtra::create(prevSpr, this, menu_selector(GestureEditor::onPrev));
    prevBtn->setPosition({60.f, 250.f});
    m_menu->addChild(prevBtn);

    m_indexLabel = CCLabelBMFont::create("0 / 0", "bigFont.fnt");
    m_indexLabel->setScale(.5f);
    m_indexLabel->setPosition({110.f, 250.f});
    m_mainLayer->addChild(m_indexLabel, 5);

    auto nextSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    nextSpr->setFlipX(true);
    nextSpr->setScale(.7f);
    auto nextBtn = CCMenuItemSpriteExtra::create(nextSpr, this, menu_selector(GestureEditor::onNext));
    nextBtn->setPosition({160.f, 250.f});
    m_menu->addChild(nextBtn);

    auto addBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("+ Add", 90, true, "goldFont.fnt", "GJ_button_01.png", 30.f, .7f),
        this, menu_selector(GestureEditor::onAdd)
    );
    addBtn->setPosition({280.f, 250.f});
    m_menu->addChild(addBtn);

    auto delBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Delete", 90, true, "goldFont.fnt", "GJ_button_06.png", 30.f, .7f),
        this, menu_selector(GestureEditor::onDelete)
    );
    delBtn->setPosition({400.f, 250.f});
    m_menu->addChild(delBtn);

    auto addActionBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("+ Action", 100, true, "goldFont.fnt", "GJ_button_02.png", 28.f, .65f),
        this, menu_selector(GestureEditor::onAddAction)
    );
    addActionBtn->setPosition({365.f, 210.f});
    m_menu->addChild(addActionBtn);

    auto removeActionBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("- Action", 100, true, "goldFont.fnt", "GJ_button_06.png", 28.f, .65f),
        this, menu_selector(GestureEditor::onRemoveAction)
    );
    removeActionBtn->setPosition({465.f, 210.f});
    m_menu->addChild(removeActionBtn);

    // ---- Rows: label, [-] value [+]
    auto addRow = [&](Row row, char const* name, float labelX, float minusX, float valueX, float plusX, float y) {
        auto label = CCLabelBMFont::create(name, "bigFont.fnt");
        label->setScale(.35f);
        label->setAnchorPoint({0.f, .5f});
        label->setPosition({labelX, y});
        m_mainLayer->addChild(label, 5);
        m_rowLabels[row] = label;

        auto minusBtn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("-", 24, true, "bigFont.fnt", "GJ_button_04.png", 24.f, .6f),
            this, menu_selector(GestureEditor::onStep)
        );
        minusBtn->setTag(static_cast<int>(row) * 2);
        minusBtn->setPosition({minusX, y});
        m_menu->addChild(minusBtn);

        auto plusBtn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("+", 24, true, "bigFont.fnt", "GJ_button_04.png", 24.f, .6f),
            this, menu_selector(GestureEditor::onStep)
        );
        plusBtn->setTag(static_cast<int>(row) * 2 + 1);
        plusBtn->setPosition({plusX, y});
        m_menu->addChild(plusBtn);

        auto value = CCLabelBMFont::create("-", "bigFont.fnt");
        value->setScale(.4f);
        value->setPosition({valueX, y});
        m_mainLayer->addChild(value, 5);
        m_values[row] = value;
    };

    // Left column
    float ly = 212.f;
    addRow(RType, "Type", 16.f, 135.f, 205.f, 275.f, ly); ly -= 24.f;
    addRow(RDir, "Direction", 16.f, 135.f, 205.f, 275.f, ly); ly -= 24.f;
    addRow(RAction, "Action", 16.f, 135.f, 205.f, 275.f, ly); ly -= 24.f;
    addRow(REnabled, "Enabled", 16.f, 135.f, 205.f, 275.f, ly); ly -= 24.f;
    addRow(RBlock, "Block jump", 16.f, 135.f, 205.f, 275.f, ly); ly -= 24.f;
    addRow(RDist, "Min swipe", 16.f, 135.f, 205.f, 275.f, ly); ly -= 24.f;
    addRow(RTime, "Max time", 16.f, 135.f, 205.f, 275.f, ly);

    // Right column (zone geometry)
    float ry = 112.f;
    addRow(RX, "Left", 304.f, 392.f, 436.f, 480.f, ry); ry -= 24.f;
    addRow(RY, "Bottom", 304.f, 392.f, 436.f, 480.f, ry); ry -= 24.f;
    addRow(RW, "Width", 304.f, 392.f, 436.f, 480.f, ry); ry -= 24.f;
    addRow(RH, "Height", 304.f, 392.f, 436.f, 480.f, ry);

    // ---- Zone preview (mini screen)
    auto frame = CCLayerColor::create(ccc4(200, 200, 200, 255), kPrevW + 2.f, kPrevH + 2.f);
    frame->setPosition({kPrevX - 1.f, kPrevY - 1.f});
    m_mainLayer->addChild(frame, 4);

    m_previewBg = CCLayerColor::create(ccc4(25, 25, 25, 255), kPrevW, kPrevH);
    m_previewBg->setPosition({kPrevX, kPrevY});
    m_mainLayer->addChild(m_previewBg, 5);

    m_previewZone = CCLayerColor::create(ccc4(70, 150, 255, 190), 10.f, 10.f);
    m_previewBg->addChild(m_previewZone, 1);

    m_previewLabel = CCLabelBMFont::create("", "bigFont.fnt");
    m_previewLabel->setScale(.3f);
    m_previewZone->addChild(m_previewLabel, 1);

    // ---- Empty state + footer
    m_emptyLabel = CCLabelBMFont::create("No gestures yet. Press + Add.", "bigFont.fnt");
    m_emptyLabel->setScale(.45f);
    m_emptyLabel->setPosition({kWidth / 2.f, 150.f});
    m_mainLayer->addChild(m_emptyLabel, 6);

    auto footer = CCLabelBMFont::create(
        "Block jump: touches that start in the zone do not make the player jump.", "chatFont.fnt"
    );
    footer->setScale(.55f);
    footer->setOpacity(170);
    footer->setPosition({kWidth / 2.f, 14.f});
    m_mainLayer->addChild(footer, 5);

    // ---- "Add" chooser overlay: Swipe / Tap / Zone
    m_chooser = CCNode::create();
    m_mainLayer->addChild(m_chooser, 200);

    auto dim = CCLayerColor::create(ccc4(0, 0, 0, 225), kWidth, kHeight);
    m_chooser->addChild(dim);

    auto chooserTitle = CCLabelBMFont::create("Add gesture", "goldFont.fnt");
    chooserTitle->setScale(.8f);
    chooserTitle->setPosition({kWidth / 2.f, 215.f});
    m_chooser->addChild(chooserTitle, 1);

    auto chooserMenu = CCMenu::create();
    chooserMenu->setPosition({0.f, 0.f});
    m_chooser->addChild(chooserMenu, 2);

    char const* names[3] = {"Swipe", "Tap", "Zone"};
    char const* textures[3] = {"GJ_button_02.png", "GJ_button_01.png", "GJ_button_05.png"};
    for (int i = 0; i < 3; i++) {
        auto btn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create(names[i], 110, true, "goldFont.fnt", textures[i], 36.f, .8f),
            this, menu_selector(GestureEditor::onChoose)
        );
        btn->setTag(i);
        btn->setPosition({kWidth / 2.f + (i - 1) * 140.f, 150.f});
        chooserMenu->addChild(btn);
    }

    auto cancelBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Cancel", 110, true, "goldFont.fnt", "GJ_button_04.png", 30.f, .7f),
        this, menu_selector(GestureEditor::onChoose)
    );
    cancelBtn->setTag(kChooseCancel);
    cancelBtn->setPosition({kWidth / 2.f, 80.f});
    chooserMenu->addChild(cancelBtn);

    m_chooser->setVisible(false);

    this->refresh();
    return true;
}

void GestureEditor::showChooser(bool show) {
    m_chooser->setVisible(show);
    m_menu->setVisible(!show);
}

void GestureEditor::refresh() {
    auto& list = tg::gestures();
    bool has = !list.empty();

    if (has) {
        m_index = std::clamp(m_index, 0, static_cast<int>(list.size()) - 1);
    }
    else {
        m_index = 0;
    }

    m_indexLabel->setString(
        has ? fmt::format("{} / {}", m_index + 1, list.size()).c_str() : "0 / 0"
    );
    m_emptyLabel->setVisible(!has);
    m_previewBg->setVisible(has);

    if (!has) {
        for (int i = 0; i < RowCount; i++) {
            setText(m_values[i], "-", 60.f, true);
        }
        return;
    }

    auto const& g = list[m_index];
    if (g.actions.empty()) m_actionIndex = 0;
    else m_actionIndex = std::clamp(m_actionIndex, 0, static_cast<int>(g.actions.size()) - 1);
    bool swipe = g.type == tg::Type::Swipe;
    bool timed = g.type != tg::Type::Zone;

    setText(m_values[RType], tg::typeName(g.type), 100.f, false);
    setText(m_values[RDir], swipe ? tg::dirName(g.dir) : "-", 100.f, !swipe);
    auto const& actions = g.actions;
    auto selectedAction = actions.empty() ? g.action : actions[m_actionIndex];
    setText(m_values[RAction],
        fmt::format("{} ({}/{})", tg::actionName(selectedAction),
            actions.empty() ? 1 : m_actionIndex + 1, std::max(1, static_cast<int>(actions.size()))),
        100.f, false);
    setText(m_values[REnabled], g.enabled ? "ON" : "OFF", 100.f, false);
    setText(m_values[RBlock], g.blockJump ? "ON" : "OFF", 100.f, false);
    setText(m_values[RDist], swipe ? fmt::format("{}", g.minDist) : "-", 100.f, !swipe);
    setText(m_values[RTime], timed ? fmt::format("{:.2f}s", g.maxTimeMs / 1000.f) : "-", 100.f, !timed);
    setText(m_values[RX], fmt::format("{}%", g.x), 34.f, false);
    setText(m_values[RY], fmt::format("{}%", g.y), 34.f, false);
    setText(m_values[RW], fmt::format("{}%", g.w), 34.f, false);
    setText(m_values[RH], fmt::format("{}%", g.h), 34.f, false);

    // Preview
    float zoneW = kPrevW * g.w / 100.f;
    float zoneH = kPrevH * g.h / 100.f;
    m_previewZone->setColor(ccc3(typeColor(g.type).r, typeColor(g.type).g, typeColor(g.type).b));
    m_previewZone->setOpacity(typeColor(g.type).a);
    m_previewZone->setContentSize({zoneW, zoneH});
    m_previewZone->setPosition({kPrevW * g.x / 100.f, kPrevH * g.y / 100.f});

    std::string text = tg::typeName(g.type);
    if (swipe) {
        text += " ";
        text += tg::dirName(g.dir);
    }
    m_previewLabel->setString(text.c_str());
    m_previewLabel->setScale(.3f);
    float labelW = m_previewLabel->getContentSize().width * .3f;
    if (labelW > zoneW - 4.f && labelW > 0.f) {
        m_previewLabel->setScale(.3f * std::max(zoneW - 4.f, 6.f) / labelW);
    }
    m_previewLabel->setPosition({zoneW / 2.f, zoneH / 2.f});
    m_previewLabel->setOpacity(g.enabled ? 255 : 120);
}

void GestureEditor::step(int row, int d) {
    auto& list = tg::gestures();
    if (list.empty()) return;
    auto& g = list[m_index];

    switch (row) {
        case RType:
            g.type = static_cast<tg::Type>((static_cast<int>(g.type) + d + 3) % 3);
            break;
        case RDir:
            if (g.type != tg::Type::Swipe) return;
            g.dir = static_cast<tg::Dir>((static_cast<int>(g.dir) + d + 4) % 4);
            break;
        case RAction: {
            if (g.actions.empty()) g.actions.push_back(g.action);
            m_actionIndex = std::clamp(m_actionIndex, 0, static_cast<int>(g.actions.size()) - 1);
            auto& action = g.actions[m_actionIndex];
            action = static_cast<tg::Action>(
                (static_cast<int>(action) + d + tg::kActionCount) % tg::kActionCount
            );
            g.action = g.actions.front();
            break;
        }
        case REnabled:
            g.enabled = !g.enabled;
            break;
        case RBlock:
            g.blockJump = !g.blockJump;
            break;
        case RDist:
            if (g.type != tg::Type::Swipe) return;
            g.minDist = std::clamp(g.minDist + d * 10, 20, 300);
            break;
        case RTime:
            if (g.type == tg::Type::Zone) return;
            g.maxTimeMs = std::clamp(g.maxTimeMs + d * 50, 100, 2000);
            break;
        case RX:
            g.x = std::clamp(g.x + d * 5, 0, 95);
            g.w = std::min(g.w, 100 - g.x);
            break;
        case RY:
            g.y = std::clamp(g.y + d * 5, 0, 95);
            g.h = std::min(g.h, 100 - g.y);
            break;
        case RW:
            g.w = std::clamp(g.w + d * 5, 5, 100 - g.x);
            break;
        case RH:
            g.h = std::clamp(g.h + d * 5, 5, 100 - g.y);
            break;
        default:
            return;
    }

    tg::saveGestures();
    this->refresh();
}

void GestureEditor::onStep(CCObject* sender) {
    int tag = static_cast<CCNode*>(sender)->getTag();
    this->step(tag / 2, (tag % 2) ? 1 : -1);
}

void GestureEditor::onPrev(CCObject*) {
    auto& list = tg::gestures();
    if (list.empty()) return;
    m_index = (m_index - 1 + static_cast<int>(list.size())) % static_cast<int>(list.size());
    m_actionIndex = 0;
    this->refresh();
}

void GestureEditor::onNext(CCObject*) {
    auto& list = tg::gestures();
    if (list.empty()) return;
    m_index = (m_index + 1) % static_cast<int>(list.size());
    m_actionIndex = 0;
    this->refresh();
}

void GestureEditor::onAdd(CCObject*) {
    this->showChooser(true);
}

void GestureEditor::onChoose(CCObject* sender) {
    int tag = static_cast<CCNode*>(sender)->getTag();
    this->showChooser(false);
    if (tag < 0 || tag > 2) return; // cancel

    auto& list = tg::gestures();
    list.push_back(tg::makeDefault(static_cast<tg::Type>(tag)));
    m_index = static_cast<int>(list.size()) - 1;
    m_actionIndex = 0;
    tg::saveGestures();
    this->refresh();
}

void GestureEditor::onDelete(CCObject*) {
    auto& list = tg::gestures();
    if (list.empty()) return;
    list.erase(list.begin() + m_index);
    m_actionIndex = 0;
    tg::saveGestures();
    this->refresh();
}

void GestureEditor::onAddAction(CCObject*) {
    auto& list = tg::gestures();
    if (list.empty()) return;
    auto& g = list[m_index];
    if (g.actions.empty()) g.actions.push_back(g.action);
    // Keep a sensible upper bound so one gesture cannot trigger an unbounded action chain.
    if (g.actions.size() >= 7) return;
    auto next = static_cast<tg::Action>(
        (static_cast<int>(g.actions.back()) + 1) % tg::kActionCount
    );
    g.actions.push_back(next);
    m_actionIndex = static_cast<int>(g.actions.size()) - 1;
    g.action = g.actions.front();
    tg::saveGestures();
    this->refresh();
}

void GestureEditor::onRemoveAction(CCObject*) {
    auto& list = tg::gestures();
    if (list.empty()) return;
    auto& g = list[m_index];
    if (g.actions.size() <= 1) return;
    m_actionIndex = std::clamp(m_actionIndex, 0, static_cast<int>(g.actions.size()) - 1);
    g.actions.erase(g.actions.begin() + m_actionIndex);
    m_actionIndex = std::min(m_actionIndex, static_cast<int>(g.actions.size()) - 1);
    g.action = g.actions.front();
    tg::saveGestures();
    this->refresh();
}
