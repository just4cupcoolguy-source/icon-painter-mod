#pragma once
#include <Geode/Geode.hpp>
#include <array>
#include <vector>
#include <filesystem>

using namespace geode::prelude;

class PainterPopup : public Popup<> {
protected:
    static constexpr int GRID = 32;
    static constexpr float CELL = 6.f;
    enum class Tool { Pen, Bucket, Eraser };

    Tool m_tool = Tool::Pen;
    ccColor4B m_color = {255, 0, 0, 255};
    std::array<ccColor4B, GRID * GRID> m_px{};
    CCNode* m_canvas = nullptr;
    CCDrawNode* m_fg = nullptr;
    CCLabelBMFont* m_toolLabel = nullptr;
    CCLabelBMFont* m_pageLabel = nullptr;
    std::vector<CCNode*> m_stripButtons;
    int m_page = 0;
    bool m_drawing = false;
    int m_lastX = -1, m_lastY = -1;

    bool setup() override;
    void loadCurrentIcon();
    void redraw();
    void setPixel(int x, int y, ccColor4B c);
    void line(int x0, int y0, int x1, int y1, ccColor4B c);
    void fill(int x, int y);
    bool touchToCell(CCTouch* t, int& x, int& y);
    bool applyTouch(CCTouch* t, bool began);
    std::vector<std::filesystem::path> listIcons();
    void rebuildStrip();

    void onTool(CCObject* sender);
    void onColor(CCObject* sender);
    void onSave(CCObject*);
    void onClear(CCObject*);
    void onReset(CCObject*);
    void onPage(CCObject* sender);
    void onLoadIcon(CCObject* sender);

    bool ccTouchBegan(CCTouch* t, CCEvent* e) override;
    void ccTouchMoved(CCTouch* t, CCEvent* e) override;
    void ccTouchEnded(CCTouch* t, CCEvent* e) override;
    void ccTouchCancelled(CCTouch* t, CCEvent* e) override;

public:
    static PainterPopup* create();
};
