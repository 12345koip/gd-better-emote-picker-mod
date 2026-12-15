#include <Geode/Geode.hpp>
#include <Geode/modify/EmotePickerPopup.hpp>
#include <kx_.custom-emotes-api/ExtendedCompatability.hpp>
#include <ranges>
#include "../Search/Search.hpp"

using namespace geode::prelude;

static constexpr std::array<const char*, 8> kHeaderNames {
    "Recents",
    "Ratings",
    "Faces",
    "Hands & Gestures",
    "Speech bubbles",
    "Game objects",
    "Symbols & Stats",
    "Boomlings"
};

constexpr float kStartingYPos = -4.0f;
constexpr float kCellXGap = 26.0f;
constexpr float kNewlineYGap = 12.0f;
constexpr float kNewSectionYGap = 26.0f;


struct EmotePlacementInfo {
    float currentYPos = kStartingYPos;
    int col = 0;
    int numPlacedInSection = 0;
    uint32_t totalPlaced = 0;
    uint32_t sectionIndex = 1; //skip recents label (placed separately)
    int maxCols;
    bool handleCustomEmotes;
};






static void placeEmoteCell(CCNode* cell, EmotePlacementInfo& info) {
    if (info.col >= info.maxCols) {
        info.currentYPos -= kCellXGap;
        info.col = 0;
    }

    cell->setVisible(true);
    cell->setPosition({21.0f + (kCellXGap * info.col), info.currentYPos - (kCellXGap / 2)});

    info.col++;
    info.numPlacedInSection++;
}

static void endEmoteSection(EmotePlacementInfo& info) {
    if (info.numPlacedInSection > 0) {
        if (info.col > 0)
            info.currentYPos -= (kNewlineYGap + 26.0f);
        else
            info.currentYPos -= kNewlineYGap;
    }

    info.col = 0;
    info.numPlacedInSection = 0;
}



class $modify(BetterEmotePickerPopup, EmotePickerPopup) {
    struct Fields {
        std::string searchQuery;
        geode::Label* noSearchResultsLabel = nullptr;
        CCSprite* draggerIcon = nullptr;
        std::array<geode::Label*, 8> vanillaSectionTitles {};
        std::map<int, geode::Label*> customSectionTitles {}; //for custom emotes API, container base against header.
    };

    static void onModify(auto& self) {
        if (!self.setHookPriorityPre("EmotePickerPopup::layoutEmoteGrid", Priority::Replace))
            log::warn("could not set hook priority for EmotePickerPopup::layoutEmoteGrid");
    }


    bool init(CCTextInputNode* input, CCPoint position, int maxEmotes, int maxLength) {
        if (!EmotePickerPopup::init(input, position, maxEmotes, maxLength))
            return false;

        //customisation settings
        const auto bgOpacity = Mod::get()->getSettingValue<int>("bg-opacity");
        const auto doHideScrollbar = Mod::get()->getSettingValue<bool>("hide-scrollbar");

        //scrollbar
        this->m_scrollContentLayer->setThumbOpacity(doHideScrollbar? 0: 100);

        //section headers
        uint32_t i = 0;
        for (const auto header: kHeaderNames) {
            auto label = geode::Label::create(header, "goldFont.fnt");
            label->setScale(0.4f);
            label->setAnchorPoint({0.0f, 0.5f});
            label->setVisible(false);
            label->setID(fmt::format("{}-header"_spr, header));
            this->m_scrollContentMenu->addChild(label);

            this->m_fields->vanillaSectionTitles[i++] = label;
        }

        //custom emotes.
        if (Loader::get()->isModLoaded("kx_.custom-emotes-api")) {
            for (const auto& container: CustomEmotes::ExtendedCompatability::GetAllCustomEmoteContainers()) {
                const auto name = container->GetName();

                auto label = geode::Label::create(name.data(), "goldFont.fnt");
                label->setScale(0.4f);
                label->setAnchorPoint({0.0f, 0.5f});
                label->setVisible(false);
                label->setID(fmt::format("{}-header-custom"_spr, name));
                this->m_scrollContentMenu->addChild(label);
                this->m_fields->customSectionTitles[container->GetParticleIndexBase()] = label;
            }
        }

        //dragger area
        auto draggerIcon = CCSprite::create("dragger.png"_spr);
        draggerIcon->setScale(0.8f);
        draggerIcon->setOpacity(125);
        draggerIcon->setID("dragger-icon"_spr);
        draggerIcon->setColor({125, 125, 125});
        draggerIcon->setPosition({
            this->m_background->getPositionX() + 53.0f,
            this->m_background->getPositionY() + 61.0f
        });
        this->m_mainLayer->addChild(draggerIcon);
        this->m_fields->draggerIcon = draggerIcon;

        //label for no search results
        auto* noSearchResultsLabel = geode::Label::create("No results :(", "bigFont.fnt");
        noSearchResultsLabel->setScale(0.55f);
        noSearchResultsLabel->setOpacity(200);
        noSearchResultsLabel->setPosition(this->m_background->getPosition());
        noSearchResultsLabel->setVisible(false);
        noSearchResultsLabel->setID("no-search-results-label"_spr);
        this->m_fields->noSearchResultsLabel = noSearchResultsLabel;
        this->m_mainLayer->addChild(noSearchResultsLabel);


        //replace bg bc it looks nicer
        const auto oldBg = this->m_background;
        const auto newBg = CCScale9Sprite::create("GJ_square01.png", {0, 0, 80, 80});
        newBg->setContentSize(oldBg->getContentSize());
        newBg->setPosition(oldBg->getPosition());
        newBg->setZOrder(oldBg->getZOrder());
        newBg->setOpacity(bgOpacity);

        this->m_mainLayer->addChild(newBg);
        oldBg->removeFromParent();
        this->m_background = newBg;

        //retexture close button
        const auto cache = CCSpriteFrameCache::sharedSpriteFrameCache();
        if (const auto frame = cache->spriteFrameByName("GJ_closeBtn_001.png")) {
            this->m_closeSprite->setDisplayFrame(frame);
            this->m_closeSprite->setScale(0.7f);
        }

        //search bar
        auto searchBar = TextInput::create(this->m_windowWidth - 35.0f, "Search...");
        searchBar->setID("search-bar"_spr);
        searchBar->setScale(0.75f);
        searchBar->setCallback([this](const std::string& input) -> void {
            this->m_fields->searchQuery = geode::utils::string::toLower(input);
            this->layoutEmoteGrid();
        });

        this->m_mainLayer->addChild(searchBar, this->m_scrollContentLayer->getZOrder());

        //un-screw (not unscrew) mobile platforms
        const auto screenSize = CCDirector::sharedDirector()->getWinSize();
        const auto availableHeight = std::max(this->m_minHeight, screenSize.height - 48.0f);
        const auto maxHeight = std::min(this->m_maxHeight, availableHeight);
        this->m_windowHeight = std::clamp(190.0f, this->m_minHeight, maxHeight);
        this->m_windowPosition = this->clampWindowOnScreen(this->m_windowPosition);
        this->applyWindowSize();

        return true;
    }


    void layoutEmoteGrid() {
        //there is one call from original init to this function before the custom stuff is set up.
        auto* recentsLabel = this->m_fields->vanillaSectionTitles[0];
        if (!recentsLabel) return;

        const bool isSearching = !this->m_fields->searchQuery.empty();

        EmotePlacementInfo info {};
        info.maxCols = std::max(3u, static_cast<uint32_t>((this->m_windowWidth - 8.0f) / kNewSectionYGap));
        info.handleCustomEmotes = Loader::get()->isModLoaded("kx_.custom-emotes-api");



        //hide all existing cells.
        for (int i = 0; i < EmoteSprite::defCount(); ++i) { //vanilla
            if (auto* cell = this->m_scrollContentMenu->getChildByTag(i))
                cell->setVisible(false);
        }

        if (info.handleCustomEmotes) { //custom
            for (auto* child: this->m_scrollContentMenu->getChildrenExt()) {
                if (child->getTag() < CustomEmotes::ExtendedCompatability::GetInitialContainerBaseIndex()) continue;
                child->setVisible(false);
            }
        }




        //hide headers in search
        for (auto* vanillaTitle: this->m_fields->vanillaSectionTitles)
            vanillaTitle->setVisible(!isSearching);
        for (auto* customTitle: this->m_fields->customSectionTitles | std::views::values)
            customTitle->setVisible(!isSearching);


        //recent emotes.
        const bool showRecents = !isSearching && !this->m_recentEmoteButtons.empty();
        recentsLabel->setVisible(showRecents);

        if (showRecents) {
            recentsLabel->setPosition({10.0f, info.currentYPos - 5.0f});
            info.currentYPos -= kNewlineYGap;
        }

        for (auto* recent: this->m_recentEmoteButtons) {
            recent->setVisible(showRecents);

            if (showRecents)
                placeEmoteCell(recent, info);
        }

        if (showRecents)
            endEmoteSection(info);


        //now we place according to search or not.
        if (isSearching)
            this->layoutEmotesWithSearch(info);
        else
            this->layoutEmotesWithoutSearch(info);
    }

    //reimplementation of what's in the binary except we typecheck in the iteration
    //to avoid the crash from the blind virtual call :p
    void refreshEnabled() {
        if (!this->m_scrollContentMenu) return;

        bool newCanAdd = this->canAddEmote();
        if (newCanAdd == this->m_canAdd) return;
        this->m_canAdd = newCanAdd;

        for (auto* child: this->m_scrollContentMenu->getChildrenExt<CCNode>()) {
            auto emoteCell = typeinfo_cast<CCMenuItemSpriteExtra*>(child);
            if (!emoteCell) continue;

            emoteCell->setEnabled(newCanAdd);
            emoteCell->setOpacity(newCanAdd? 255: 90);
        }
    }


    #ifndef GEODE_IS_MACOS
    //allows dragging inside the dragger label without having to mess with that class
    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override {
        if (!this->m_isEmotePicker) //hooking this in EditorWindowPopup doesnt work for every platform but mac. yay.
            return EmotePickerPopup::ccTouchBegan(touch, event);

        auto* icon = this->m_fields->draggerIcon;
        const auto localSpace = icon->getParent()->convertToNodeSpace(touch->getLocation());
        this->m_allowDraggingAnywhere = icon->boundingBox().containsPoint(localSpace);

        return EmotePickerPopup::ccTouchBegan(touch, event);
    }
    #endif

    //end of hooks






    void layoutEmotesWithSearch(EmotePlacementInfo& placementInfo) {
        uint32_t totalPlaced = 0;

        //vanilla emotes matching query.
        const auto matchingVanillaIndices = BetterEmotePicker::Search::GetEmotesMatchingSearch(this->m_fields->searchQuery);

        for (const auto matchingIndex: matchingVanillaIndices) {
            const EmoteDef* def = EmoteSprite::defAtIndex(matchingIndex);
            if (!def || !def->m_name) continue;

            if (auto* cell = this->m_scrollContentMenu->getChildByTag(matchingIndex)) {
                placeEmoteCell(cell, placementInfo);
                totalPlaced++;
            }
        }



        //custom emotes matching query.
        if (!placementInfo.handleCustomEmotes) {
            endEmoteSection(placementInfo);
            this->m_fields->noSearchResultsLabel->setVisible(totalPlaced == 0);
            this->m_scrollContentLayer->setContentHeight(5.0f - placementInfo.currentYPos);

            return;
        }

        for (const auto& container: CustomEmotes::ExtendedCompatability::GetAllCustomEmoteContainers()) {
            if (!container->IsEnabled()) continue;

            for (const auto* def: container->GetAllCustomEmoteDefs()) {
                if (!def->IsEnabled()) continue;

                const std::string_view name = def->GetEmoteDef()->m_name;
                auto* cell = this->m_scrollContentMenu->getChildByTag(def->GetAbsoluteParticleIndex());

                if (cell && name.find(this->m_fields->searchQuery) != std::string_view::npos) { //matches search.
                    placeEmoteCell(cell, placementInfo);
                    totalPlaced++;
                } else if (cell)
                    cell->setVisible(false);
            }
        }

        endEmoteSection(placementInfo);
        this->m_fields->noSearchResultsLabel->setVisible(totalPlaced == 0);
        this->m_scrollContentLayer->setContentHeight(5.0f - placementInfo.currentYPos);
    }

    void layoutEmotesWithoutSearch(EmotePlacementInfo& placementInfo) {
        this->m_fields->noSearchResultsLabel->setVisible(false);
        uint32_t totalPlaced = 0;

        for (auto i = 0; i < EmoteSprite::defCount(); ++i) { //vanilla emotes
            EmoteDef* def = EmoteSprite::defAtIndex(i);
            if (def->m_isAlias) continue;

            if (!def->m_name) { //section terminator.
                endEmoteSection(placementInfo);
                placementInfo.col = 0;
                placementInfo.numPlacedInSection = 0;

                //header for next section.
                auto* nextHeader = this->m_fields->vanillaSectionTitles[placementInfo.sectionIndex++];
                nextHeader->setPosition({10.0f, placementInfo.currentYPos - 5.0f});
                nextHeader->setVisible(true);
                placementInfo.currentYPos -= kNewlineYGap;

                continue;
            }

            auto* cell = this->m_scrollContentMenu->getChildByTag(i);
            if (!cell) continue;

            placeEmoteCell(cell, placementInfo);
            totalPlaced++;
        }

        endEmoteSection(placementInfo);

        //custom emotes.
        if (!placementInfo.handleCustomEmotes) {
            this->m_scrollContentLayer->setContentHeight(5.0f - placementInfo.currentYPos);
            return;
        };

        for (const auto& container: CustomEmotes::ExtendedCompatability::GetAllCustomEmoteContainers()) {
            const auto& allDefs = container->GetAllCustomEmoteDefs();
            if (allDefs.empty()) continue;

            auto* header = this->m_fields->customSectionTitles[container->GetParticleIndexBase()];
            if (!container->IsEnabled()) {
                header->setVisible(false);
                continue;
            }

            header->setVisible(true);
            header->setPosition({10.0f, placementInfo.currentYPos - 5.0f});
            placementInfo.numPlacedInSection = 0;
            placementInfo.col = 0;
            placementInfo.currentYPos -= kNewlineYGap;

            for (const auto* def: allDefs) {
                if (!def->IsEnabled()) continue;

                auto* cell = this->m_scrollContentMenu->getChildByTag(def->GetAbsoluteParticleIndex());
                if (!cell) continue;

                placeEmoteCell(cell, placementInfo);
            }

            endEmoteSection(placementInfo);
        }

        this->m_scrollContentLayer->setContentHeight(5.0f - placementInfo.currentYPos);
    }
};