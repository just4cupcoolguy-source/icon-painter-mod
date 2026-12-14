#include <Geode/Geode.hpp>
#include <Geode/modify/GJGarageLayer.hpp>
#include "PainterPopup.hpp"

using namespace geode::prelude;

class $modify(PainterGarage, GJGarageLayer) {
    bool init() {
        if (!GJGarageLayer::init()) return false;

        auto spr = ButtonSprite::create("Paint");
        spr->setScale(0.7f);
        auto btn = CCMenuItemSpriteExtra::create(spr, nullptr, this, menu_selector(PainterGarage::onPaint));

        auto menu = CCMenu::create();
        menu->addChild(btn);
        menu->setPosition({60.f, 40.f});
        menu->setID("paint-menu"_spr);
        this->addChild(menu);
        return true;
    }

    void onPaint(CCObject*) {
        if (auto p = PainterPopup::create()) p->show();
    }
};
