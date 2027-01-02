#include <Geode/Geode.hpp>
#include <Geode/modify/EditorWindowPopup.hpp>

using namespace geode::prelude;

static void placeSearchBar(const EditorWindowPopup* popup) {
    auto bar = popup->m_mainLayer->getChildByID("search-bar"_spr);
    if (!bar) return;

    const auto centre = popup->m_background->getPosition();
    bar->setPosition({
        centre.x - 33.0f,
        centre.y + (popup->m_windowHeight / 2) - 20.0f
    });
}

static void placeDragger(const EditorWindowPopup* popup) {
    auto* icon = static_cast<CCSprite*>(popup->m_mainLayer->getChildByID("dragger-icon"_spr));
    if (!icon) return; //all because of 1 (one) and only 1 (one) call before this is initialised...

    auto* searchBar = static_cast<geode::TextInput*>(popup->m_mainLayer->getChildByID("search-bar"_spr));
    const auto bounds = popup->m_background->boundingBox();

    icon->setPosition({
        bounds.getMaxX() - 59.0f,
        searchBar->getPositionY()
    });
}




class $modify(ModifiedEditorWindowPopup, EditorWindowPopup) {
    struct Fields {
        float baseScale = 0.7f; //leaving this here in case i ever need to change it (ik its hardcoded)
        bool shownPressed = false;
    };

    void layoutWindow() {
        EditorWindowPopup::layoutWindow();
        if (!this->m_isEmotePicker) return;

        this->m_closeSprite->setPositionX(
            this->m_background->getPositionX() + (this->m_background->getContentWidth() / 2 - 1.0f)
        );

        //so the emotes in the scroller don't crop over the bottom line of the background.
        this->m_scrollContentLayer->setPositionY(this->m_scrollContentLayer->getPositionY() + 2.0f);
    }

    void applyWindowSize() {
        EditorWindowPopup::applyWindowSize();
        if (!this->m_isEmotePicker) return;

        this->m_scrollContentLayer->setViewSize({
            this->m_windowWidth,
            this->m_windowHeight - 34.0f
        });

        reinterpret_cast<EmotePickerPopup*>(this)->layoutEmoteGrid();
        placeSearchBar(this);
        placeDragger(this);
    }

    bool beginTouch(CCTouch* touch, CCEvent* event) {
        if (!this->m_isEmotePicker) return EditorWindowPopup::beginTouch(touch, event);

        const auto ret = EditorWindowPopup::beginTouch(touch, event);
        this->setCloseVisual(this->m_closeButtonTouch);
        return ret;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent* event) {
        EditorWindowPopup::ccTouchMoved(touch, event);

        if (this->m_isEmotePicker)
            this->setCloseVisual(this->m_closeButtonTouch && this->isInCloseButton(touch->getLocation()));
    }

    void ccTouchEnded(CCTouch* touch, CCEvent* event) {
        EditorWindowPopup::ccTouchEnded(touch, event);

        if (this->m_isEmotePicker)
            this->setCloseVisual(false);
    }

    void ccTouchCancelled(CCTouch* touch, CCEvent* event) {
        EditorWindowPopup::ccTouchCancelled(touch, event);

        if (this->m_isEmotePicker)
            this->setCloseVisual(false);
    }


    #ifdef GEODE_IS_MACOS
    //so the override in EmotePickerPopup doesnt work on mac because
    //instead of emitting a thunk it emitted an entirely new copy
    //of the function for the secondary vtable entry. With `this` adjustments built in.
    //Thanks, apple clang. Additionally, using this hook for all platforms
    //breaks dragging for all platforms BUT macOS. you can probably see my frustration.
    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override {
        if (!this->m_isEmotePicker) return EditorWindowPopup::ccTouchBegan(touch, event);

        auto* icon = this->m_mainLayer->getChildByID("dragger-icon"_spr);
        if (!icon) return EditorWindowPopup::ccTouchBegan(touch, event);

        auto localSpace = icon->getParent()->convertToNodeSpace(touch->getLocation());
        this->m_allowDraggingAnywhere = icon->boundingBox().containsPoint(localSpace);

        return EditorWindowPopup::ccTouchBegan(touch, event);
    }
    #endif










    void setCloseVisual(const bool pressed) {
        if (!this->m_closeSprite) return;
        this->m_closeSprite->setOpacity(255);
        auto* fields = this->m_fields.self();

        if (pressed == fields->shownPressed) return;
        fields->shownPressed = pressed;

        this->m_closeSprite->stopActionByTag(0);
        auto scale = CCScaleTo::create(
            pressed? 0.3f: 0.4f,
            pressed? fields->baseScale * 1.26f: fields->baseScale
        );

        const auto anim = CCEaseBounceOut::create(scale);
        anim->setTag(0);
        this->m_closeSprite->runAction(anim);
    }
};