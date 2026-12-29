#pragma once

#include <Geode/Geode.hpp>

#include <string_view>

// The red dot that shows a level is being played with the 2.1 ship, so recordings can be checked.
//
// Mega Hack's own cheat indicator is used when it's on screen. Its API can only force its own hacks
// on or off, not report a cheat, so its dot is recolored instead. This goes by how 9.3.3 draws it. If
// that ever changes, or the player has it hidden, the dot isn't found and this mod shows its own.

constexpr cocos2d::ccColor3B CHEATING_RED = {255, 0, 0};

// Looks the same as Mega Hack's, since that's what people checking records know.
inline cocos2d::CCLabelBMFont* createRedDot() {
    auto dot = cocos2d::CCLabelBMFont::create(".", "bigFont.fnt");
    dot->setColor(CHEATING_RED);
    return dot;
}

class CheatIndicator : public cocos2d::CCNode {
public:
    // Right below Mega Hack's status text (99). It recolors its dot after every game update, so the
    // red has to go on just before the text is drawn.
    static constexpr int Z_ORDER = 98;

    static CheatIndicator* create() {
        auto ret = new CheatIndicator();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    bool init() override {
        if (!CCNode::init()) return false;

        // The dot is only the bottom part of the label, so this puts it in the top left corner.
        m_dot = createRedDot();
        m_dot->setScale(1.2f);
        m_dot->setAnchorPoint({0.f, 0.f});
        m_dot->setPosition({3.f, cocos2d::CCDirector::get()->getWinSize().height - 17.f});
        this->addChild(m_dot);
        return true;
    }

    void visit() override {
        m_dot->setVisible(!this->turnMegaHackRed());
        CCNode::visit();
    }

private:
    // Any fainter and it's too easy to miss. Mega Hack uses this for its end screen dot.
    static constexpr int MIN_OPACITY = 64;

    cocos2d::CCLabelBMFont* m_dot = nullptr;

    // Returns whether Mega Hack's dot can be seen.
    bool turnMegaHackRed() {
        bool visible = false;
        for (auto node : this->getParent()->getChildrenExt()) {
            // Anything below this has already been drawn, so it's too late to recolor it.
            if (node->getZOrder() <= this->getZOrder()) continue;
            if (geode::cocos::getObjectName(node) != "mega::hacks::status::Manager") continue;

            for (auto child : node->getChildrenExt()) {
                if (auto label = geode::cast::typeinfo_cast<cocos2d::CCLabelBMFont*>(child)) {
                    visible |= turnLabelRed(label);
                }
            }
        }
        return visible;
    }

    // The indicator is a ". " somewhere in the text, with its dot scaled up to 3x.
    static bool turnLabelRed(cocos2d::CCLabelBMFont* label) {
        bool visible = false;
        std::string_view text = label->getString();
        for (size_t i = text.find(". "); i != text.npos; i = text.find(". ", i + 1)) {
            if (i >= label->getChildrenCount()) break;

            auto dot = geode::cast::typeinfo_cast<cocos2d::CCSprite*>(
                label->getChildren()->objectAtIndex(i)
            );
            if (!dot || dot->getScale() < 2.f) continue;

            dot->setColor(CHEATING_RED);
            visible |= geode::cocos::nodeIsVisible(dot) && dot->getDisplayedOpacity() >= MIN_OPACITY;
        }
        return visible;
    }
};

// Mega Hack's end screen dot is a separate label, which it only colors once.
inline void showRedDotOnEndScreen(cocos2d::CCNode* mainLayer, cocos2d::CCNode* list) {
    bool found = false;
    for (auto child : mainLayer->getChildrenExt()) {
        auto label = geode::cast::typeinfo_cast<cocos2d::CCLabelBMFont*>(child);
        if (!label || std::string_view(label->getString()) != ".") continue;
        label->setColor(CHEATING_RED);
        found = true;
    }
    if (found) return;

    // Same place as Mega Hack's.
    auto dot = createRedDot();
    dot->setPosition(list->getPosition() + cocos2d::CCPoint{10.f, list->getContentSize().height});
    mainLayer->addChild(dot, 101);
}
