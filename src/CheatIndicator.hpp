#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/OverlayManager.hpp>

#include "FreePlace.hpp"

// The red tag that shows a level is being played with the 2.1 ship, so recordings can be checked.
//
// It only depends on this mod's own physics. It never changes another mod's indicator or text, so it
// can't turn green or go away when a cheat from somewhere else is turned off. It only looks where
// other texts are, to stay out of their way.
class CheatIndicator : public cocos2d::CCNode {
public:
    // Just above the end screen (1001), so it stays visible there too.
    static constexpr int Z_ORDER = 1002;

    static CheatIndicator* create(PlayLayer* layer) {
        auto ret = new CheatIndicator();
        if (ret->init(layer)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    // Set again before every frame, in case another mod changes labels that aren't its own.
    void visit() override {
        this->setVisible(true);
        m_label->setVisible(true);
        m_label->setOpacity(OPACITY);
        m_label->setColor({ 255, 60, 60 });
        CCNode::visit();
    }

private:
    // Half see-through. With less, it can't be read on dark levels.
    static constexpr GLubyte OPACITY = 130;
    static constexpr float SCALE = 0.38f;
    static constexpr float MARGIN = 3.f;
    // Seconds between looking for texts in the way.
    static constexpr float INTERVAL = 0.25f;

    PlayLayer* m_layer = nullptr;
    cocos2d::CCLabelBMFont* m_label = nullptr;

    bool init(PlayLayer* layer) {
        if (!CCNode::init()) return false;
        m_layer = layer;

        m_label = cocos2d::CCLabelBMFont::create("2.1 Ship", "bigFont.fnt");
        if (!m_label) return false;
        m_label->setScale(SCALE);
        m_label->setAnchorPoint({ 1.f, 0.f });
        m_label->setPosition({ cocos2d::CCDirector::get()->getWinSize().width - MARGIN, MARGIN });
        this->addChild(m_label);

        this->schedule(schedule_selector(CheatIndicator::makeWay), INTERVAL);
        return true;
    }

    static place::Box getBox(cocos2d::CCNode* node) {
        auto const size = node->getContentSize();
        auto const box = cocos2d::CCRectApplyAffineTransform({ 0.f, 0.f, size.width, size.height }, node->nodeToWorldTransform());
        return { box.getMinX(), box.getMinY(), box.getMaxX(), box.getMaxY() };
    }

    // Goes above every text that is in the way, no matter which mod it is from. It never goes back
    // down, so it doesn't jump around when a text comes and goes.
    void makeWay(float) {
        // The end screen moves its own texts across the screen.
        if (m_layer->m_hasCompletedLevel) return;

        std::vector<place::Box> texts;
        this->findTexts(m_layer, texts);
        this->findTexts(geode::OverlayManager::get(), texts);

        auto const box = getBox(m_label);
        float const height = place::findFreeHeight(box, texts, 1.f, cocos2d::CCDirector::get()->getWinSize().height / 2.f);
        m_label->setPositionY(m_label->getPositionY() + height - box.bottom);
    }

    void findTexts(cocos2d::CCNode* node, std::vector<place::Box>& texts) {
        if (!node || node == this || !node->isVisible()) return;
        // The level itself. Its texts move with the camera.
        if (
            node == m_layer->m_objectLayer || node == m_layer->m_shaderLayer ||
            node == m_layer->m_inShaderObjectLayer || node == m_layer->m_aboveShaderObjectLayer
        ) return;
        if (geode::cast::typeinfo_cast<cocos2d::CCLabelProtocol*>(node)) {
            auto const box = getBox(node);
            if (box.right > box.left && box.top > box.bottom) texts.push_back(box);
            return;
        }
        // Holds a lot of pictures, but no texts.
        if (geode::cast::typeinfo_cast<cocos2d::CCSpriteBatchNode*>(node)) return;
        for (auto child : node->getChildrenExt()) this->findTexts(child, texts);
    }
};
