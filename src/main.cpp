#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <random>
#include <vector>
#include <cmath>
#include <algorithm>

using namespace geode::prelude;

static float rnd(float a, float b) {
    static std::mt19937 rng{std::random_device{}()};
    return std::uniform_real_distribution<float>(a, b)(rng);
}

// Palette
static const ccColor4F kBlood     = {0.75f, 0.02f, 0.04f, 1.f};
static const ccColor4F kBloodDark = {0.45f, 0.00f, 0.02f, 1.f};
static const ccColor4F kFlesh     = {0.62f, 0.10f, 0.12f, 1.f};
static const ccColor4F kFleshHi   = {0.90f, 0.35f, 0.38f, 1.f};
static const ccColor4F kGut       = {0.88f, 0.50f, 0.55f, 1.f};
static const ccColor4F kGutDark   = {0.65f, 0.28f, 0.33f, 1.f};
static const ccColor4F kBone      = {0.96f, 0.93f, 0.85f, 1.f};

// One flying piece: a CCDrawNode with simple physics
class GutPiece : public CCDrawNode {
    CCPoint m_vel;
    float m_spin = 0.f;
    float m_age = 0.f;
    float m_life = 1.5f;
    float m_gravity = -1400.f;

public:
    static GutPiece* create(CCPoint vel, float spin, float life) {
        auto ret = new GutPiece();
        if (ret->init()) {
            ret->m_vel = vel;
            ret->m_spin = spin;
            ret->m_life = life;
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    void onEnter() override {
        CCDrawNode::onEnter();
        this->scheduleUpdate();
    }

    void update(float dt) override {
        m_age += dt;
        m_vel.y += m_gravity * dt;
        m_vel.x *= (1.f - 0.6f * dt); // air drag
        this->setPosition(this->getPosition() + m_vel * dt);
        this->setRotation(this->getRotation() + m_spin * dt);

        // shrink out over the last 30% of life
        float t = m_age / m_life;
        if (t > 0.7f) this->setScale(std::max(0.f, 1.f - (t - 0.7f) / 0.3f));
        if (m_age >= m_life) this->removeFromParent();
    }

    // --- shape builders ---

    void drawChunk(float size) {
        int n = (int)rnd(6, 10);
        std::vector<CCPoint> v;
        for (int i = 0; i < n; i++) {
            float a = (float)i / n * 2.f * M_PI;
            float r = size * rnd(0.6f, 1.1f);
            v.push_back({cosf(a) * r, sinf(a) * r});
        }
        this->drawPolygon(v.data(), n, kFlesh, 1.f, kBloodDark);
        this->drawDot({-size * 0.25f, size * 0.25f}, size * 0.25f, kFleshHi);
    }

    void drawIntestine(float len) {
        int segs = (int)rnd(6, 11);
        float step = len / segs;
        float amp = rnd(3.f, 7.f);
        float phase = rnd(0, 6.28f);
        CCPoint prev = {-len / 2, 0};
        for (int i = 1; i <= segs; i++) {
            CCPoint p = {-len / 2 + i * step, sinf(phase + i * 1.3f) * amp};
            this->drawSegment(prev, p, 3.2f, kGutDark);
            this->drawSegment(prev, p, 2.2f, kGut);
            prev = p;
        }
    }

    void drawBone(float len) {
        CCPoint a = {-len / 2, 0}, b = {len / 2, 0};
        this->drawSegment(a, b, 1.8f, kBone);
        this->drawDot(a + CCPoint(0, 2), 2.4f, kBone);
        this->drawDot(a - CCPoint(0, 2), 2.4f, kBone);
        this->drawDot(b + CCPoint(0, 2), 2.4f, kBone);
        this->drawDot(b - CCPoint(0, 2), 2.4f, kBone);
    }

    void drawDrop(float r) {
        this->drawDot({0, 0}, r, kBlood);
    }
};

// Quick red flash at the death point
static void spawnFlash(CCNode* parent, CCPoint pos) {
    auto flash = CCDrawNode::create();
    flash->drawDot({0, 0}, 20.f, {0.85f, 0.f, 0.f, 0.7f});
    flash->setPosition(pos);
    flash->setScale(0.3f);
    parent->addChild(flash, 9999);
    flash->runAction(CCSequence::create(
        CCEaseOut::create(CCScaleTo::create(0.15f, 2.2f), 2.f),
        CCScaleTo::create(0.1f, 0.f),
        CCRemoveSelf::create(),
        nullptr
    ));
}

static void spawnGuts(CCNode* parent, CCPoint pos, float amount) {
    spawnFlash(parent, pos);

    auto add = [&](GutPiece* p) {
        p->setPosition(pos + CCPoint(rnd(-6, 6), rnd(-6, 6)));
        p->setRotation(rnd(0, 360));
        parent->addChild(p, 10000);
    };

    auto randVel = [](float minS, float maxS) {
        float a = rnd(0.15f, 2.99f); // mostly upward fan
        float s = rnd(minS, maxS);
        return CCPoint(cosf(a) * s, sinf(a) * s);
    };

    int chunks = (int)(10 * amount);
    int guts   = (int)(4 * amount);
    int bones  = (int)(2 * amount);
    int drops  = (int)(40 * amount);

    for (int i = 0; i < chunks; i++) {
        auto p = GutPiece::create(randVel(250, 650), rnd(-720, 720), rnd(1.2f, 2.0f));
        p->drawChunk(rnd(3.5f, 7.5f));
        add(p);
    }
    for (int i = 0; i < guts; i++) {
        auto p = GutPiece::create(randVel(200, 500), rnd(-400, 400), rnd(1.4f, 2.2f));
        p->drawIntestine(rnd(22, 40));
        add(p);
    }
    for (int i = 0; i < bones; i++) {
        auto p = GutPiece::create(randVel(300, 700), rnd(-900, 900), rnd(1.2f, 1.8f));
        p->drawBone(rnd(10, 16));
        add(p);
    }
    for (int i = 0; i < drops; i++) {
        auto p = GutPiece::create(randVel(150, 850), 0, rnd(0.6f, 1.4f));
        p->drawDrop(rnd(1.2f, 3.0f));
        add(p);
    }
}

static void showSplatter(CCNode* layer) {
    auto spr = CCSprite::create("splatter.png"_spr);
    if (!spr) return;
    auto win = CCDirector::sharedDirector()->getWinSize();
    float base = 340.f / spr->getContentSize().width;   // ~340 points wide on screen
    spr->setID("brutal-splatter"_spr);
    spr->setPosition({win.width / 2, win.height / 2 + 10.f});
    spr->setScale(base * 1.6f);
    spr->setOpacity(0);
    layer->addChild(spr, 10000);
    spr->runAction(CCSequence::create(
        CCDelayTime::create(0.05f),
        CCSpawn::create(
            CCFadeTo::create(0.05f, 255),
            CCEaseBackOut::create(CCScaleTo::create(0.25f, base)),
            nullptr
        ),
        CCDelayTime::create(0.45f),
        CCFadeOut::create(0.2f),
        CCRemoveSelf::create(),
        nullptr
    ));
}

static void removeSplatter(CCNode* layer) {
    if (auto s = layer->getChildByID("brutal-splatter"_spr)) s->removeFromParent();
}

static bool s_slowMoActive = false;

static void setSlowMo(bool on) {
    auto sched = CCDirector::sharedDirector()->getScheduler();
    if (on) {
        float speed = (float)Mod::get()->getSettingValue<double>("slow-mo-speed");
        sched->setTimeScale(std::clamp(speed, 0.05f, 1.f));
        s_slowMoActive = true;
    } else if (s_slowMoActive) {
        sched->setTimeScale(1.f);
        s_slowMoActive = false;
    }
}

class $modify(GutsPlayLayer, PlayLayer) {
    void destroyPlayer(PlayerObject* player, GameObject* obj) {
        bool wasDead = player && player->m_isDead;
        PlayLayer::destroyPlayer(player, obj);

        // Only fire on an actual new death (skips the anticheat spike call, noclip, etc.)
        if (!player || wasDead || !player->m_isDead) return;
        if (!Mod::get()->getSettingValue<bool>("enabled")) return;

        auto parent = player->getParent();
        if (!parent || !m_objectLayer) return;

        // Spawn in the object layer so pieces scroll with the level
        CCPoint world = parent->convertToWorldSpace(player->getPosition());
        CCPoint local = m_objectLayer->convertToNodeSpace(world);

        float amount = (float)Mod::get()->getSettingValue<double>("gore-amount");
        spawnGuts(m_objectLayer, local, amount);

        if (Mod::get()->getSettingValue<bool>("splatter")) showSplatter(this);

        if (Mod::get()->getSettingValue<bool>("sound")) {
            FMODAudioEngine::sharedEngine()->playEffect("gore.ogg"_spr);
        }

        if (Mod::get()->getSettingValue<bool>("slow-mo")) setSlowMo(true);
    }

    // Back to normal speed on respawn / restart / leaving the level
    void resetLevel() {
        setSlowMo(false);
        removeSplatter(this);
        PlayLayer::resetLevel();
    }

    void onQuit() {
        setSlowMo(false);
        PlayLayer::onQuit();
    }

    void levelComplete() {
        setSlowMo(false);
        PlayLayer::levelComplete();
    }
};
