#include <Geode/Geode.hpp>
#include <Geode/modify/CCSprite.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <algorithm>
#include <string>

using namespace geode::prelude;

namespace {
constexpr int kJumpButton = 1;

bool g_bufferPending = false;
bool g_userHoldingJump = false;
bool g_releaseBufferedTap = false;
int g_ticksRemaining = 0;
CCLabelBMFont* g_status = nullptr;

bool enabled(char const* key) {
    return Mod::get()->getSettingValue<bool>(key);
}

int configuredBufferTicks() {
    auto value = Mod::get()->getSettingValue<std::string>("input-buffer-ticks");
    try {
        int ticks = std::stoi(value);
        if (ticks == 2 || ticks == 4 || ticks == 8 || ticks == 16 || ticks == 32) {
            return ticks;
        }
    } catch (...) {}
    return 8;
}

void updateStatus() {
    if (!g_status) return;
    bool on = enabled("input-buffer-enabled");
    g_status->setVisible(on);
    if (!on) return;

    if (g_bufferPending) {
        auto message = fmt::format("INPUT BUFFER  •  {} TICKS", g_ticksRemaining);
        g_status->setString(message.c_str());
    } else {
        g_status->setString("INPUT BUFFER  •  READY");
    }
}

void clearBuffer() {
    g_bufferPending = false;
    g_userHoldingJump = false;
    g_releaseBufferedTap = false;
    g_ticksRemaining = 0;
    updateStatus();
}
}

class $modify(ElementsSprite, CCSprite) {
    void draw() {
        if (enabled("performance-enabled")) {
            auto size = getContentSize();
            if (getOpacity() == 0 || getScaleX() == 0.f || getScaleY() == 0.f ||
                size.width <= 0.f || size.height <= 0.f) {
                return;
            }
        }
        CCSprite::draw();
    }
};

class $modify(ElementsGameLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        if (!enabled("input-buffer-enabled") || button != kJumpButton ||
            !PlayLayer::get() || !isPlayer1) {
            GJBaseGameLayer::handleButton(down, button, isPlayer1);
            return;
        }

        auto player = m_player1;
        if (!player || player->m_isDead || player->m_isDashing) {
            GJBaseGameLayer::handleButton(down, button, isPlayer1);
            return;
        }

        bool landingMode = !player->m_isShip && !player->m_isBird &&
                           !player->m_isDart && !player->m_isSwing;
        if (!landingMode) {
            GJBaseGameLayer::handleButton(down, button, isPlayer1);
            return;
        }

        if (down && player->m_isOnGround) {
            GJBaseGameLayer::handleButton(true, button, isPlayer1);
            return;
        }

        // Capture an airborne jump press instead of sending it immediately.
        if (down && !player->m_isOnGround) {
            if (!g_bufferPending) {
                g_bufferPending = true;
                g_userHoldingJump = true;
                g_ticksRemaining = configuredBufferTicks();
                updateStatus();
            }
            return;
        }

        // Remember the physical release, but don't send a release for a press
        // that has not yet been delivered to the game.
        if (!down && g_bufferPending) {
            g_userHoldingJump = false;
            return;
        }

        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    void update(float dt) {
        GJBaseGameLayer::update(dt);

        // A buffered press whose physical release happened in midair becomes
        // a short tap: release it on the following gameplay update.
        if (g_releaseBufferedTap) {
            g_releaseBufferedTap = false;
            GJBaseGameLayer::handleButton(false, kJumpButton, true);
        }

        if (!g_bufferPending) {
            updateStatus();
            return;
        }

        if (!enabled("input-buffer-enabled")) {
            clearBuffer();
            return;
        }

        auto player = m_player1;
        if (!player || player->m_isDead) {
            clearBuffer();
            return;
        }

        // This counter advances once per gameplay update, not by elapsed time.
        if (player->m_isOnGround) {
            g_bufferPending = false;
            g_ticksRemaining = 0;
            GJBaseGameLayer::handleButton(true, kJumpButton, true);
            if (!g_userHoldingJump) {
                g_releaseBufferedTap = true;
            }
            updateStatus();
            return;
        }

        --g_ticksRemaining;
        if (g_ticksRemaining <= 0) {
            clearBuffer();
        } else {
            updateStatus();
        }
    }
};

class $modify(ElementsPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;

        auto win = CCDirector::sharedDirector()->getWinSize();
        g_status = CCLabelBMFont::create("INPUT BUFFER  •  READY", "bigFont.fnt");
        if (g_status) {
            g_status->setAnchorPoint({0.f, 1.f});
            g_status->setPosition({8.f, win.height - 8.f});
            g_status->setScale(0.32f);
            g_status->setOpacity(190);
            g_status->setZOrder(10000);
            g_status->setID("elements-tools-buffer-status");
            this->addChild(g_status);
            updateStatus();
        }
        return true;
    }

    void resetLevel() {
        clearBuffer();
        PlayLayer::resetLevel();
    }

    void onQuit() {
        clearBuffer();
        g_status = nullptr;
        PlayLayer::onQuit();
    }
};
