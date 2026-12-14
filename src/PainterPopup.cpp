#include "PainterPopup.hpp"
#include <algorithm>
#include <cmath>

static bool sameColor(ccColor4B a, ccColor4B b) {
    if (a.a == 0 && b.a == 0) return true;
    return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a;
}

static const ccColor3B PALETTE[16] = {
    {255, 0, 0},   {255, 140, 0}, {255, 230, 0}, {140, 255, 0},
    {0, 200, 60},  {0, 230, 230}, {0, 100, 255}, {150, 50, 255},
    {255, 0, 200}, {255, 150, 190}, {255, 255, 255}, {180, 180, 180},
    {100, 100, 100}, {0, 0, 0},   {130, 80, 40}, {240, 200, 150}
};

PainterPopup* PainterPopup::create() {
    auto ret = new PainterPopup();
    if (ret->initAnchored(440.f, 290.f)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool PainterPopup::setup() {
    this->setTitle("Icon Painter");

    // ---- canvas ----
    m_canvas = CCNode::create();
    m_mainLayer->addChildAtPosition(m_canvas, Anchor::BottomLeft, {20, 64}, false);

    auto bg = CCDrawNode::create();
    for (int y = 0; y < GRID; y++) {
        for (int x = 0; x < GRID; x++) {
            float g = ((x + y) % 2 == 0) ? 0.30f : 0.38f;
            CCPoint v[4] = {{x * CELL, y * CELL}, {(x + 1) * CELL, y * CELL},
                            {(x + 1) * CELL, (y + 1) * CELL}, {x * CELL, (y + 1) * CELL}};
            bg->drawPolygon(v, 4, ccc4f(g, g, g, 1.f), 0.f, ccc4f(g, g, g, 1.f));
        }
    }
    m_canvas->addChild(bg);
    m_fg = CCDrawNode::create();
    m_canvas->addChild(m_fg);

    // ---- tool buttons ----
    const char* names[3] = {"Pen", "Bucket", "Eraser"};
    float xs[3] = {262, 330, 400};
    for (int i = 0; i < 3; i++) {
        auto spr = ButtonSprite::create(names[i]);
        spr->setScale(0.55f);
        auto btn = CCMenuItemSpriteExtra::create(spr, nullptr, this, menu_selector(PainterPopup::onTool));
        btn->setTag(i);
        m_buttonMenu->addChildAtPosition(btn, Anchor::BottomLeft, {xs[i], 232}, false);
    }
    m_toolLabel = CCLabelBMFont::create("Tool: Pen", "bigFont.fnt");
    m_toolLabel->setScale(0.4f);
    m_mainLayer->addChildAtPosition(m_toolLabel, Anchor::BottomLeft, {330, 205}, false);

    // ---- palette ----
    for (int i = 0; i < 16; i++) {
        auto sq = CCSprite::createWithSpriteFrameName("whiteSquare60_001.png");
        sq->setColor(PALETTE[i]);
        sq->setScale(0.33f);
        auto btn = CCMenuItemSpriteExtra::create(sq, nullptr, this, menu_selector(PainterPopup::onColor));
        btn->setTag(i);
        float px = 246 + (i % 8) * 24;
        float py = 175 - (i / 8) * 26;
        m_buttonMenu->addChildAtPosition(btn, Anchor::BottomLeft, {px, py}, false);
    }

    // ---- save / clear / reset ----
    const char* acts[3] = {"Save", "Clear", "Reset"};
    SEL_MenuHandler hs[3] = {menu_selector(PainterPopup::onSave), menu_selector(PainterPopup::onClear),
                             menu_selector(PainterPopup::onReset)};
    float ax[3] = {270, 330, 390};
    for (int i = 0; i < 3; i++) {
        auto spr = ButtonSprite::create(acts[i]);
        spr->setScale(0.55f);
        auto btn = CCMenuItemSpriteExtra::create(spr, nullptr, this, hs[i]);
        m_buttonMenu->addChildAtPosition(btn, Anchor::BottomLeft, {ax[i], 118}, false);
    }

    // ---- My Icons strip ----
    m_pageLabel = CCLabelBMFont::create("My Icons", "goldFont.fnt");
    m_pageLabel->setScale(0.5f);
    m_mainLayer->addChildAtPosition(m_pageLabel, Anchor::BottomLeft, {330, 90}, false);

    for (int dir = 0; dir < 2; dir++) {
        auto arrow = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        arrow->setScale(0.5f);
        if (dir == 1) arrow->setFlipX(true);
        auto btn = CCMenuItemSpriteExtra::create(arrow, nullptr, this, menu_selector(PainterPopup::onPage));
        btn->setTag(dir == 0 ? -1 : 1);
        m_buttonMenu->addChildAtPosition(btn, Anchor::BottomLeft, {dir == 0 ? 236.f : 424.f, 52}, false);
    }

    this->loadCurrentIcon();
    this->rebuildStrip();
    return true;
}

// ---------- icon loading ----------
void PainterPopup::loadCurrentIcon() {
    m_px.fill({0, 0, 0, 0});
    auto gm = GameManager::get();
    auto sp = SimplePlayer::create(gm->getPlayerFrame());
    if (!sp) { this->redraw(); return; }
    sp->setColor(gm->colorForIdx(gm->getPlayerColor()));
    sp->setSecondColor(gm->colorForIdx(gm->getPlayerColor2()));

    auto cs = sp->getContentSize();
    float side = std::max(cs.width, cs.height);
    if (side < 1.f) side = 30.f;
    sp->setScale((GRID - 2.f) / side);
    sp->setPosition({GRID / 2.f, GRID / 2.f});

    auto rt = CCRenderTexture::create(GRID, GRID);
    rt->beginWithClear(0, 0, 0, 0);
    sp->visit();
    rt->end();

    auto img = rt->newCCImage(true);
    if (img) {
        int w = img->getWidth(), h = img->getHeight();
        auto data = img->getData();
        if (data && w > 0 && h > 0 && img->getDataLen() >= w * h * 4) {
            for (int row = 0; row < GRID; row++) {
                for (int x = 0; x < GRID; x++) {
                    int sx = x * w / GRID, sy = row * h / GRID;
                    auto p = data + (sy * w + sx) * 4;
                    int gy = GRID - 1 - row;
                    m_px[gy * GRID + x] = {p[0], p[1], p[2], p[3]};
                }
            }
        }
        img->release();
    }
    this->redraw();
}

// ---------- drawing ----------
void PainterPopup::redraw() {
    m_fg->clear();
    for (int y = 0; y < GRID; y++) {
        for (int x = 0; x < GRID; x++) {
            auto c = m_px[y * GRID + x];
            if (c.a == 0) continue;
            CCPoint v[4] = {{x * CELL, y * CELL}, {(x + 1) * CELL, y * CELL},
                            {(x + 1) * CELL, (y + 1) * CELL}, {x * CELL, (y + 1) * CELL}};
            auto f = ccc4f(c.r / 255.f, c.g / 255.f, c.b / 255.f, c.a / 255.f);
            m_fg->drawPolygon(v, 4, f, 0.f, f);
        }
    }
}

void PainterPopup::setPixel(int x, int y, ccColor4B c) {
    if (x < 0 || y < 0 || x >= GRID || y >= GRID) return;
    m_px[y * GRID + x] = c;
}

void PainterPopup::line(int x0, int y0, int x1, int y1, ccColor4B c) {
    int dx = std::abs(x1 - x0), dy = -std::abs(y1 - y0);
    int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    while (true) {
        this->setPixel(x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

void PainterPopup::fill(int sx, int sy) {
    auto target = m_px[sy * GRID + sx];
    if (sameColor(target, m_color)) return;
    std::vector<std::pair<int, int>> st{{sx, sy}};
    while (!st.empty()) {
        auto [x, y] = st.back();
        st.pop_back();
        if (x < 0 || y < 0 || x >= GRID || y >= GRID) continue;
        auto& p = m_px[y * GRID + x];
        if (!sameColor(p, target)) continue;
        p = m_color;
        st.push_back({x + 1, y}); st.push_back({x - 1, y});
        st.push_back({x, y + 1}); st.push_back({x, y - 1});
    }
}

// ---------- touch ----------
bool PainterPopup::touchToCell(CCTouch* t, int& x, int& y) {
    auto p = m_canvas->convertToNodeSpace(t->getLocation());
    x = (int)std::floor(p.x / CELL);
    y = (int)std::floor(p.y / CELL);
    return x >= 0 && y >= 0 && x < GRID && y < GRID;
}

bool PainterPopup::applyTouch(CCTouch* t, bool began) {
    int x, y;
    if (!this->touchToCell(t, x, y)) return false;
    if (began) {
        m_drawing = true;
        m_lastX = x; m_lastY = y;
    }
    if (!m_drawing) return false;

    if (m_tool == Tool::Bucket) {
        if (began) this->fill(x, y);
    } else {
        ccColor4B c = (m_tool == Tool::Eraser) ? ccColor4B{0, 0, 0, 0} : m_color;
        if (m_lastX < 0) { m_lastX = x; m_lastY = y; }
        this->line(m_lastX, m_lastY, x, y, c);
        m_lastX = x; m_lastY = y;
    }
    this->redraw();
    return true;
}

bool PainterPopup::ccTouchBegan(CCTouch* t, CCEvent* e) {
    if (this->applyTouch(t, true)) return true;
    return Popup<>::ccTouchBegan(t, e);
}
void PainterPopup::ccTouchMoved(CCTouch* t, CCEvent* e) {
    if (m_drawing) this->applyTouch(t, false);
    else Popup<>::ccTouchMoved(t, e);
}
void PainterPopup::ccTouchEnded(CCTouch* t, CCEvent* e) {
    m_drawing = false; m_lastX = m_lastY = -1;
    Popup<>::ccTouchEnded(t, e);
}
void PainterPopup::ccTouchCancelled(CCTouch* t, CCEvent* e) {
    m_drawing = false; m_lastX = m_lastY = -1;
    Popup<>::ccTouchCancelled(t, e);
}

// ---------- buttons ----------
void PainterPopup::onTool(CCObject* sender) {
    int i = static_cast<CCNode*>(sender)->getTag();
    m_tool = (Tool)i;
    const char* n[3] = {"Tool: Pen", "Tool: Bucket", "Tool: Eraser"};
    m_toolLabel->setString(n[i]);
}

void PainterPopup::onColor(CCObject* sender) {
    int i = static_cast<CCNode*>(sender)->getTag();
    m_color = {PALETTE[i].r, PALETTE[i].g, PALETTE[i].b, 255};
    if (m_tool == Tool::Eraser) {
        m_tool = Tool::Pen;
        m_toolLabel->setString("Tool: Pen");
    }
}

void PainterPopup::onClear(CCObject*) {
    m_px.fill({0, 0, 0, 0});
    this->redraw();
}

void PainterPopup::onReset(CCObject*) {
    this->loadCurrentIcon();
}

void PainterPopup::onSave(CCObject*) {
    auto dir = Mod::get()->getSaveDir() / "icons";
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);

    int n = 1;
    std::filesystem::path path;
    do {
        path = dir / fmt::format("icon_{:03}.png", n++);
    } while (std::filesystem::exists(path));

    std::vector<unsigned char> data(GRID * GRID * 4);
    for (int row = 0; row < GRID; row++) {
        for (int x = 0; x < GRID; x++) {
            auto c = m_px[(GRID - 1 - row) * GRID + x];
            auto p = &data[(row * GRID + x) * 4];
            p[0] = c.r; p[1] = c.g; p[2] = c.b; p[3] = c.a;
        }
    }

    auto img = new CCImage();
    bool ok = img->initWithImageData(data.data(), (int)data.size(), CCImage::kFmtRawData, GRID, GRID, 8);
    if (ok) ok = img->saveToFile(path.string().c_str(), false);
    img->release();

    if (ok) {
        CCTextureCache::get()->removeTextureForKey(path.string().c_str());
        Notification::create(fmt::format("Saved {}", path.filename().string()), NotificationIcon::Success)->show();
        auto count = this->listIcons().size();
        m_page = (int)((count - 1) / 6);
        this->rebuildStrip();
    } else {
        Notification::create("Couldn't save the icon", NotificationIcon::Error)->show();
    }
}

// ---------- My Icons strip ----------
std::vector<std::filesystem::path> PainterPopup::listIcons() {
    std::vector<std::filesystem::path> v;
    auto dir = Mod::get()->getSaveDir() / "icons";
    std::error_code ec;
    if (!std::filesystem::exists(dir, ec)) return v;
    for (auto& e : std::filesystem::directory_iterator(dir, ec)) {
        if (e.path().extension() == ".png") v.push_back(e.path());
    }
    std::sort(v.begin(), v.end());
    return v;
}

void PainterPopup::rebuildStrip() {
    for (auto b : m_stripButtons) b->removeFromParent();
    m_stripButtons.clear();

    auto icons = this->listIcons();
    int pages = std::max(1, (int)((icons.size() + 5) / 6));
    m_page = std::clamp(m_page, 0, pages - 1);
    m_pageLabel->setString(fmt::format("My Icons {}/{}", m_page + 1, pages).c_str());

    for (int i = 0; i < 6; i++) {
        size_t idx = m_page * 6 + i;
        if (idx >= icons.size()) break;
        auto spr = CCSprite::create(icons[idx].string().c_str());
        if (!spr) continue;
        spr->getTexture()->setAliasTexParameters();
        float w = spr->getContentSize().width;
        if (w > 0) spr->setScale(26.f / w);
        auto btn = CCMenuItemSpriteExtra::create(spr, nullptr, this, menu_selector(PainterPopup::onLoadIcon));
        btn->setTag((int)idx);
        m_buttonMenu->addChildAtPosition(btn, Anchor::BottomLeft, {255.f + i * 30.f, 52}, false);
        m_stripButtons.push_back(btn);
    }
}

void PainterPopup::onPage(CCObject* sender) {
    m_page += static_cast<CCNode*>(sender)->getTag();
    this->rebuildStrip();
}

void PainterPopup::onLoadIcon(CCObject* sender) {
    auto icons = this->listIcons();
    size_t idx = static_cast<CCNode*>(sender)->getTag();
    if (idx >= icons.size()) return;

    auto img = new CCImage();
    if (img->initWithImageFile(icons[idx].string().c_str(), CCImage::kFmtPng)) {
        int w = img->getWidth(), h = img->getHeight();
        auto data = img->getData();
        if (data && w == GRID && h == GRID && img->getDataLen() >= w * h * 4) {
            for (int row = 0; row < GRID; row++) {
                for (int x = 0; x < GRID; x++) {
                    auto p = data + (row * w + x) * 4;
                    m_px[(GRID - 1 - row) * GRID + x] = {p[0], p[1], p[2], p[3]};
                }
            }
            this->redraw();
        }
    }
    img->release();
}
