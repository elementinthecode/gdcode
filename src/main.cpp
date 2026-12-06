#include <Geode/Geode.hpp>
#include <Geode/modify/CCSprite.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <algorithm>
using namespace geode::prelude;
namespace {
constexpr int kJumpButton=1;
bool g_bufferHeld=false, g_bufferPlayer1=true;
float g_bufferElapsed=0.f;
CCLabelBMFont* g_status=nullptr;
bool enabled(const char* key){return Mod::get()->getSettingValue<bool>(key);}
float maxBufferSeconds(){return static_cast<float>(Mod::get()->getSettingValue<int64_t>("input-buffer-window"))/1000.f;}
void updateStatus(){if(!g_status)return;bool on=enabled("input-buffer-enabled");g_status->setVisible(on);if(on)g_status->setString(g_bufferHeld?"INPUT BUFFER  •  HOLDING":"INPUT BUFFER  •  READY");}
void clearBuffer(){g_bufferHeld=false;g_bufferElapsed=0.f;updateStatus();}
}
class $modify(ElementsSprite, CCSprite){
void draw(){if(enabled("performance-enabled")){auto size=getContentSize();if(getOpacity()==0||getScaleX()==0.f||getScaleY()==0.f||size.width<=0.f||size.height<=0.f)return;}CCSprite::draw();}
};
class $modify(ElementsGameLayer, GJBaseGameLayer){
void handleButton(bool down,int button,bool isPlayer1){
if(!enabled("input-buffer-enabled")||button!=kJumpButton||!PlayLayer::get()||!isPlayer1){GJBaseGameLayer::handleButton(down,button,isPlayer1);return;}
auto player=m_player1;
if(!player||player->m_isDead||player->m_isDashing){GJBaseGameLayer::handleButton(down,button,isPlayer1);return;}
bool landingMode=!player->m_isShip&&!player->m_isBird&&!player->m_isDart&&!player->m_isSwing;
if(!landingMode||player->m_isOnGround){GJBaseGameLayer::handleButton(down,button,isPlayer1);return;}
if(down&&!g_bufferHeld){g_bufferHeld=true;g_bufferPlayer1=isPlayer1;g_bufferElapsed=0.f;GJBaseGameLayer::handleButton(true,button,isPlayer1);updateStatus();return;}
if(!down&&g_bufferHeld)return;
GJBaseGameLayer::handleButton(down,button,isPlayer1);
}
void update(float dt){
GJBaseGameLayer::update(dt);updateStatus();if(!g_bufferHeld)return;
if(!enabled("input-buffer-enabled")){GJBaseGameLayer::handleButton(false,kJumpButton,g_bufferPlayer1);clearBuffer();return;}
g_bufferElapsed+=std::max(0.f,dt);auto player=m_player1;
bool landed=!player||player->m_isDead||player->m_isOnGround;
bool expired=g_bufferElapsed>=maxBufferSeconds();
if(landed||expired){GJBaseGameLayer::handleButton(false,kJumpButton,g_bufferPlayer1);clearBuffer();}
}
};
class $modify(ElementsPlayLayer, PlayLayer){
bool init(GJGameLevel* level,bool useReplay,bool dontCreateObjects){
if(!PlayLayer::init(level,useReplay,dontCreateObjects))return false;
auto win=CCDirector::sharedDirector()->getWinSize();
g_status=CCLabelBMFont::create("INPUT BUFFER  •  READY","bigFont.fnt");
if(g_status){g_status->setAnchorPoint({0.f,1.f});g_status->setPosition({8.f,win.height-8.f});g_status->setScale(0.32f);g_status->setOpacity(190);g_status->setZOrder(10000);g_status->setID("elements-tools-buffer-status");this->addChild(g_status);updateStatus();}
return true;
}
void resetLevel(){if(g_bufferHeld)GJBaseGameLayer::handleButton(false,kJumpButton,g_bufferPlayer1);clearBuffer();PlayLayer::resetLevel();}
void onQuit(){if(g_bufferHeld)GJBaseGameLayer::handleButton(false,kJumpButton,g_bufferPlayer1);clearBuffer();g_status=nullptr;PlayLayer::onQuit();}
};
