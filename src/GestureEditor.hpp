#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>

#include "Gestures.hpp"

// Popup where gestures are added, removed and tuned.
class GestureEditor : public geode::Popup {
protected:
    enum Row {
        RType, RDir, RAction, REnabled, RBlock, RDist, RTime,
        RX, RY, RW, RH,
        RowCount
    };

    int m_index = 0;
    int m_actionIndex = 0;

    cocos2d::CCMenu* m_menu = nullptr;
    cocos2d::CCLabelBMFont* m_indexLabel = nullptr;
    cocos2d::CCLabelBMFont* m_emptyLabel = nullptr;
    cocos2d::CCLabelBMFont* m_rowLabels[RowCount] = {};
    cocos2d::CCLabelBMFont* m_values[RowCount] = {};

    cocos2d::CCLayerColor* m_previewBg = nullptr;
    cocos2d::CCLayerColor* m_previewZone = nullptr;
    cocos2d::CCLabelBMFont* m_previewLabel = nullptr;

    cocos2d::CCNode* m_chooser = nullptr;

    bool init();
    void refresh();
    void step(int row, int delta);
    void showChooser(bool show);

public:
    static GestureEditor* create();

    void onStep(cocos2d::CCObject* sender);
    void onPrev(cocos2d::CCObject* sender);
    void onNext(cocos2d::CCObject* sender);
    void onAdd(cocos2d::CCObject* sender);
    void onDelete(cocos2d::CCObject* sender);
    void onChoose(cocos2d::CCObject* sender);
    void onAddAction(cocos2d::CCObject* sender);
    void onRemoveAction(cocos2d::CCObject* sender);
};
