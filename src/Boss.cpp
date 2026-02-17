#include "Boss.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <map>

namespace {
void fireAimedFan(std::vector<Bullet>& bullets, const sf::Vector2f& origin, const sf::Vector2f& target,
                  int count, float spreadRadians, float speed, Bullet::Style style, int damage = 1,
                  sf::Time lifetime = sf::Time::Zero) {
    if (count <= 0 || speed <= 0.f) return;

    sf::Vector2f dir = target - origin;
    float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
    if (len <= 0.0001f) {
        dir = sf::Vector2f(0.f, 1.f);
    } else {
        dir /= len;
    }

    float baseAngle = std::atan2(dir.y, dir.x);
    float start = -spreadRadians * 0.5f;
    float step = (count == 1) ? 0.f : spreadRadians / static_cast<float>(count - 1);

    for (int i = 0; i < count; ++i) {
        float angle = baseAngle + start + static_cast<float>(i) * step;
        sf::Vector2f velocity(std::cos(angle) * speed, std::sin(angle) * speed);
        bullets.emplace_back(origin, velocity, true, damage, Bullet::Type::Straight, style, lifetime);
    }
}

void fireRing(std::vector<Bullet>& bullets, const sf::Vector2f& origin, int count, float speed,
              float baseAngleRadians, Bullet::Style style, int damage = 1,
              sf::Time lifetime = sf::Time::Zero) {
    if (count <= 0 || speed < 0.f) return;

    float step = (2.f * 3.14159265f) / static_cast<float>(count);
    for (int i = 0; i < count; ++i) {
        float angle = baseAngleRadians + step * static_cast<float>(i);
        sf::Vector2f velocity(std::cos(angle) * speed, std::sin(angle) * speed);
        bullets.emplace_back(origin, velocity, true, damage, Bullet::Type::Straight, style, lifetime);
    }
}
}

Boss::Boss(float x, float y)
: Enemy(Enemy::Elite, x, y)
, mCurrentAttackIndex(0)
, mTimer(sf::Time::Zero)
, mMovingToTarget(false)
, mPhaseFinished(false)
, mIsTransitioning(false)
, mTransitionTimer(sf::Time::Zero)
, mTransitionConfig()
, mTransitionPhase(TransitionPhase::None)
, mTransitionPreparedNextAttack(false)
{
    disableAutoRetreat();

    mShape.setSize(sf::Vector2f(60.f, 60.f));
    mShape.setOrigin(30.f, 30.f);
    mShape.setFillColor(sf::Color::Red);
    mShape.setOutlineThickness(3.f);
    mShape.setOutlineColor(sf::Color::White);
    
    mHitbox.setRadius(60.f); // Larger hitbox for easier hitting
    mHitbox.setOrigin(30.f, 30.f);
    
    // Initial movement
    moveTo(mTransitionConfig.repositionTarget.x, mTransitionConfig.repositionTarget.y);
}

void Boss::addPhase(int nonSpellHp, int nonSpellPattern, float nonSpellDuration,
                    int spellHp, int spellPattern, float spellDuration, std::string spellName) {
    addAttack(BossAttackType::NonSpell, nonSpellHp, nonSpellPattern, nonSpellDuration);
    addAttack(BossAttackType::SpellCard, spellHp, spellPattern, spellDuration, spellName);

    // Initialize HP if first
    if (mAttacks.size() == 2) {
        mHitpoints = nonSpellHp;
    }
}

void Boss::addAttack(BossAttackType type, int hp, int patternId, float duration, const std::string& name) {
    BossAttack attack;
    attack.type = type;
    attack.maxHp = std::max(1, hp);
    attack.currentHp = attack.maxHp;
    attack.duration = std::max(0.5f, duration);
    attack.patternId = patternId;
    attack.name = (type == BossAttackType::SpellCard) ? name : "";
    mAttacks.push_back(attack);

    if (mAttacks.size() == 1) {
        mHitpoints = attack.maxHp;
    }
}

void Boss::setTransitionConfig(const BossTransitionConfig& config) {
    mTransitionConfig = config;
    mTransitionConfig.repositionSpeed = std::max(40.f, mTransitionConfig.repositionSpeed);
    mTransitionConfig.arrivalThreshold = std::max(1.f, mTransitionConfig.arrivalThreshold);
    if (mTransitionConfig.exitPause < sf::Time::Zero) mTransitionConfig.exitPause = sf::Time::Zero;
    if (mTransitionConfig.introPause < sf::Time::Zero) mTransitionConfig.introPause = sf::Time::Zero;
}

BossTransitionConfig Boss::getTransitionConfig() const {
    return mTransitionConfig;
}

void Boss::update(sf::Time deltaTime) {
    // 1. Movement logic (Calculates velocity or sets position directly)
    updateMovement(deltaTime);

    // 2. Apply Physics (Velocity -> Position)
    Entity::update(deltaTime);

    // 3. Keep boss within bounds
    sf::Vector2f pos = getPosition();
    if (pos.x < 50.f) setPosition(50.f, pos.y);
    if (pos.x > 550.f) setPosition(550.f, pos.y);

    // 4. Sync visual and hitbox with entity position
    mShape.setPosition(getPosition());
    mHitbox.setPosition(getPosition());

    // 5. Handle transition state
    if (mIsTransitioning) {
        mTransitionTimer += deltaTime;

        if (mTransitionPhase == TransitionPhase::ExitPause) {
            setVelocity(0.f, 0.f);
            if (mTransitionTimer >= mTransitionConfig.exitPause) {
                mTransitionPhase = TransitionPhase::Reposition;
                mTransitionTimer = sf::Time::Zero;
                moveTo(mTransitionConfig.repositionTarget.x, mTransitionConfig.repositionTarget.y);
            }
        } else if (mTransitionPhase == TransitionPhase::Reposition) {
            if (!mMovingToTarget && !mTransitionPreparedNextAttack) {
                mCurrentAttackIndex++;
                mTransitionPreparedNextAttack = true;

                if (mCurrentAttackIndex < mAttacks.size()) {
                    mAttacks[mCurrentAttackIndex].currentHp = mAttacks[mCurrentAttackIndex].maxHp;
                    mHitpoints = mAttacks[mCurrentAttackIndex].maxHp;
                    mTransitionPhase = TransitionPhase::IntroPause;
                    mTransitionTimer = sf::Time::Zero;
                    onPhaseBegin();
                } else {
                    mHitpoints = 0;
                    mIsTransitioning = false;
                    mTransitionPhase = TransitionPhase::None;
                }
            }
        } else if (mTransitionPhase == TransitionPhase::IntroPause) {
            setVelocity(0.f, 0.f);
            if (mTransitionTimer >= mTransitionConfig.introPause) {
                mIsTransitioning = false;
                mTransitionPhase = TransitionPhase::None;
                mTransitionTimer = sf::Time::Zero;
                mTimer = sf::Time::Zero;
                onTransitionEnd(mCurrentAttackIndex);
            }
        }
        return; // Skip attack logic during transition
    }
    
    // 6. Attack Logic
    if (mAttacks.empty() || mCurrentAttackIndex >= mAttacks.size()) return;
    
    mTimer += deltaTime;
    
    // Check for timeout
    if (mTimer.asSeconds() >= mAttacks[mCurrentAttackIndex].duration) {
        takeDamage(mAttacks[mCurrentAttackIndex].currentHp); // Force next phase
    }
}

void Boss::updateMovement(sf::Time deltaTime) {
    if (mMovingToTarget) {
        sf::Vector2f pos = getPosition();
        sf::Vector2f dir = mTargetPos - pos;
        float dist = std::sqrt(dir.x*dir.x + dir.y*dir.y);
        
        if (dist < mTransitionConfig.arrivalThreshold) {
            setPosition(mTargetPos);
            setVelocity(0.f, 0.f);
            mMovingToTarget = false;
        } else {
            dir /= dist;
            setVelocity(dir * mTransitionConfig.repositionSpeed);
        }
    }
}

DropData Boss::getPhaseDrops() const {
    // Default drops
    return {5, 5, 1000};
}

void Boss::tryShoot(sf::Time deltaTime, std::vector<Bullet>& bullets, sf::Vector2f playerPos) {
    if (mIsTransitioning) return;
    if (mAttacks.empty() || mCurrentAttackIndex >= mAttacks.size()) return;
    
    int patternId = mAttacks[mCurrentAttackIndex].patternId;
    executePattern(patternId, deltaTime, bullets, playerPos);
}

void Boss::executePattern(int patternId, sf::Time deltaTime, std::vector<Bullet>& bullets, sf::Vector2f playerPos) {
    // Default implementation does nothing
    // Subclasses should override this
}

// ==========================================
// Specific Boss Implementations
// ==========================================

class Boss1 : public Boss {
private:
    enum Pattern {
        NonSpell1 = 1,
        Spell1 = 2,
        NonSpell2 = 3,
        Spell2 = 4
    };

    struct PatternRuntime {
        bool initialized = false;
        sf::Vector2f anchor = sf::Vector2f(300.f, 100.f);
        int volleyCount = 0;
        int moveState = 0;
        int pointIndex = 0;
    };
    std::map<int, PatternRuntime> mRuntime;
    int mLastPatternId = -1;

    PatternRuntime& runtimeFor(int patternId) {
        return mRuntime[patternId];
    }

    void resetForPatternSwitch(int patternId) {
        if (mLastPatternId == patternId) return;
        mLastPatternId = patternId;
        mFireTimer = sf::seconds(0.85f);
    }

    void fireNonSpell1(PatternRuntime& rt, sf::Time deltaTime, std::vector<Bullet>& bullets, sf::Vector2f playerPos) {
        (void)rt;
        mFireTimer -= deltaTime;
        if (mFireTimer > sf::Time::Zero) return;

        fireAimedFan(bullets, getPosition(), playerPos, 5, 0.62f, 250.f, Bullet::Style::EnemyNeedle);
        mFireTimer = sf::seconds(0.75f);
    }

    void fireSpell1(PatternRuntime& rt, sf::Time deltaTime, std::vector<Bullet>& bullets, sf::Vector2f playerPos) {
        (void)rt;
        mFireTimer -= deltaTime;
        if (mFireTimer > sf::Time::Zero) return;

        fireAimedFan(bullets, getPosition(), playerPos, 7, 0.68f, 300.f, Bullet::Style::EnemyDiamond);
        mFireTimer = sf::seconds(0.48f);
    }

    void fireNonSpell2(PatternRuntime& rt, sf::Time deltaTime, std::vector<Bullet>& bullets, sf::Vector2f playerPos) {
        mFireTimer -= deltaTime;

        if (rt.moveState == 1 || rt.moveState == 3) {
            if (mMovingToTarget) return;
            if (mFireTimer > sf::Time::Zero) return;

            fireAimedFan(bullets, getPosition(), playerPos, 5, 0.62f, 255.f, Bullet::Style::EnemyNeedle);
            mFireTimer = sf::seconds(0.72f);

            rt.volleyCount++;
            if (rt.volleyCount >= 3) {
                rt.volleyCount = 0;
                if (rt.moveState == 1) rt.moveState = 2;
                else rt.moveState = 0;
            }
        }
    }

    void fireSpell2(PatternRuntime& rt, sf::Time deltaTime, std::vector<Bullet>& bullets, sf::Vector2f playerPos) {
        static const sf::Vector2f points[3] = {
            sf::Vector2f(180.f, 120.f),
            sf::Vector2f(420.f, 120.f),
            sf::Vector2f(300.f, 190.f)
        };

        if (!rt.initialized) {
            float nearestDist = 1e30f;
            int nearest = 0;
            sf::Vector2f pos = getPosition();
            for (int i = 0; i < 3; ++i) {
                sf::Vector2f d = points[i] - pos;
                float ds = d.x * d.x + d.y * d.y;
                if (ds < nearestDist) {
                    nearestDist = ds;
                    nearest = i;
                }
            }
            rt.pointIndex = nearest;
            rt.initialized = true;
            moveTo(points[rt.pointIndex].x, points[rt.pointIndex].y);
            mFireTimer = sf::seconds(0.5f);
            return;
        }

        if (mMovingToTarget) return;

        mFireTimer -= deltaTime;
        if (mFireTimer > sf::Time::Zero) return;

        sf::Vector2f pos = getPosition();
        fireRing(bullets, pos, 12, 0.f, 0.f, Bullet::Style::EnemyDiamond, 1, sf::seconds(6.0f));
        fireAimedFan(bullets, pos, playerPos, 7, 0.74f, 265.f, Bullet::Style::EnemyNeedle);

        rt.pointIndex = (rt.pointIndex + 1) % 3;
        moveTo(points[rt.pointIndex].x, points[rt.pointIndex].y);
        mFireTimer = sf::seconds(0.92f);
    }

    void moveNonSpell1(PatternRuntime& rt, float time) {
        if (!rt.initialized) {
            rt.anchor = getPosition();
            rt.anchor.x = std::clamp(rt.anchor.x, 110.f, 490.f);
            rt.anchor.y = std::clamp(rt.anchor.y, 90.f, 140.f);
            rt.initialized = true;
        }

        float maxLeft = rt.anchor.x - 60.f;
        float maxRight = 540.f - rt.anchor.x;
        float amplitude = std::clamp(std::min(maxLeft, maxRight), 30.f, 70.f);
        float x = rt.anchor.x + std::sin(time * 1.5f) * amplitude;
        setPosition(x, rt.anchor.y);
        setVelocity(0.f, 0.f);
    }

    void moveSpell1(PatternRuntime& rt, float time) {
        if (!rt.initialized) {
            rt.anchor = getPosition();
            rt.anchor.x = std::clamp(rt.anchor.x, 170.f, 430.f);
            rt.anchor.y = std::clamp(rt.anchor.y, 90.f, 140.f);
            rt.initialized = true;
        }

        float angle = -1.5708f + time * 1.35f;
        float x = rt.anchor.x + std::cos(angle) * 96.f;
        float y = rt.anchor.y + 52.f + std::sin(angle) * 52.f;
        setPosition(x, y);
        setVelocity(0.f, 0.f);
    }

    void moveNonSpell2(PatternRuntime& rt) {
        if (!rt.initialized) {
            rt.moveState = 0;
            rt.volleyCount = 0;
            rt.initialized = true;
        }

        if (rt.moveState == 0) {
            moveTo(150.f, 100.f);
            rt.moveState = 1;
        } else if (rt.moveState == 2) {
            moveTo(450.f, 100.f);
            rt.moveState = 3;
        }
    }

public:
    Boss1(float x, float y) : Boss(x, y) {
        setAppearance(sf::Vector2f(80.f, 80.f), sf::Color::Red);

        BossTransitionConfig transition = getTransitionConfig();
        transition.exitPause = sf::seconds(0.65f);
        transition.introPause = sf::seconds(1.0f);
        transition.repositionTarget = sf::Vector2f(300.f, 105.f);
        transition.repositionSpeed = 280.f;
        setTransitionConfig(transition);
        
        // Phase 1: Warmup -> Silent Selene
        addPhase(500, NonSpell1, 60.f, 500, Spell1, 45.f, "Forbidden Magic: Starfall");
        
        // Phase 2: More Warmup -> Starfall
        addPhase(500, NonSpell2, 60.f, 1000, Spell2, 60.f, "Moon Sign: Silent Selene");
    }

    void onPhaseBegin() override {
        mRuntime.clear();
        mLastPatternId = -1;
        mFireTimer = sf::seconds(1.0f);
    }

    void executePattern(int patternId, sf::Time deltaTime, std::vector<Bullet>& bullets, sf::Vector2f playerPos) override {
        resetForPatternSwitch(patternId);
        PatternRuntime& rt = runtimeFor(patternId);

        switch (patternId) {
            case NonSpell1:
                fireNonSpell1(rt, deltaTime, bullets, playerPos);
                break;
            case Spell1:
                fireSpell1(rt, deltaTime, bullets, playerPos);
                break;
            case NonSpell2:
                fireNonSpell2(rt, deltaTime, bullets, playerPos);
                break;
            case Spell2:
                fireSpell2(rt, deltaTime, bullets, playerPos);
                break;
            default:
                break;
        }
    }
    
    void updateMovement(sf::Time deltaTime) override {
        Boss::updateMovement(deltaTime);
        if (mMovingToTarget || mIsTransitioning) return;
        if (mAttacks.empty() || mCurrentAttackIndex >= mAttacks.size()) return;

        int patternId = mAttacks[mCurrentAttackIndex].patternId;
        float time = mTimer.asSeconds();
        PatternRuntime& rt = runtimeFor(patternId);

        switch (patternId) {
            case NonSpell1:
                moveNonSpell1(rt, time);
                break;
            case Spell1:
                moveSpell1(rt, time);
                break;
            case NonSpell2:
                moveNonSpell2(rt);
                break;
            case Spell2:
                setVelocity(0.f, 0.f);
                break;
            default:
                setVelocity(0.f, 0.f);
                break;
        }
    }

    DropData getPhaseDrops() const override {
        if (isSpellCardActive()) {
            return {10, 10, 2000}; // More drops for Spell Card
        } else {
            return {2, 2, 500}; // Less drops for Non-Spell
        }
    }
};

class Boss2 : public Boss {
private:
    enum Pattern {
        NonSpellA = 11,
        SpellA = 12,
        NonSpellB = 13,
        SpellB = 14
    };

    struct PatternRuntime {
        bool initialized = false;
        sf::Vector2f anchor = sf::Vector2f(300.f, 105.f);
        int moveState = 0;
        int volley = 0;
        float spinDeg = 0.f;
    };

    std::map<int, PatternRuntime> mRuntime;
    int mLastPatternId = -1;

    PatternRuntime& runtimeFor(int patternId) {
        return mRuntime[patternId];
    }

    void resetForPatternSwitch(int patternId, sf::Time warmup) {
        if (mLastPatternId == patternId) return;
        mLastPatternId = patternId;
        mFireTimer = warmup;
    }

    void fireNonSpellA(PatternRuntime& rt, sf::Time deltaTime, std::vector<Bullet>& bullets, sf::Vector2f playerPos) {
        mFireTimer -= deltaTime;
        if (mFireTimer > sf::Time::Zero) return;

        sf::Vector2f pos = getPosition();
        fireAimedFan(bullets, pos, playerPos, 7, 0.78f, 275.f, Bullet::Style::EnemyNeedle);
        if (rt.volley % 2 == 0) {
            fireRing(bullets, pos, 10, 185.f, rt.spinDeg * 3.14159265f / 180.f, Bullet::Style::EnemyOrb);
        }

        rt.volley++;
        rt.spinDeg += 10.f;
        mFireTimer = sf::seconds(0.62f);
    }

    void fireSpellA(PatternRuntime& rt, sf::Time deltaTime, std::vector<Bullet>& bullets, sf::Vector2f playerPos) {
        mFireTimer -= deltaTime;
        if (mFireTimer > sf::Time::Zero) return;

        sf::Vector2f pos = getPosition();
        float baseRad = rt.spinDeg * 3.14159265f / 180.f;
        fireRing(bullets, pos, 16, 175.f, baseRad, Bullet::Style::EnemyDiamond);
        fireRing(bullets, pos, 16, 220.f, -baseRad * 1.15f, Bullet::Style::EnemyRing);
        fireAimedFan(bullets, pos, playerPos, 5, 0.40f, 285.f, Bullet::Style::EnemyNeedle);

        rt.spinDeg += 14.f;
        mFireTimer = sf::seconds(0.46f);
    }

    void fireNonSpellB(PatternRuntime& rt, sf::Time deltaTime, std::vector<Bullet>& bullets, sf::Vector2f playerPos) {
        mFireTimer -= deltaTime;
        if (rt.moveState == 1 || rt.moveState == 3 || rt.moveState == 5) {
            if (mMovingToTarget) return;
            if (mFireTimer > sf::Time::Zero) return;

            sf::Vector2f pos = getPosition();
            fireAimedFan(bullets, pos, playerPos, 9, 0.86f, 270.f, Bullet::Style::EnemyDiamond);
            fireRing(bullets, pos, 8, 140.f, 0.f, Bullet::Style::EnemyOrb);

            rt.volley++;
            mFireTimer = sf::seconds(0.68f);

            if (rt.volley >= 2) {
                rt.volley = 0;
                if (rt.moveState == 1) rt.moveState = 2;
                else if (rt.moveState == 3) rt.moveState = 4;
                else rt.moveState = 0;
            }
        }
    }

    void fireSpellB(PatternRuntime& rt, sf::Time deltaTime, std::vector<Bullet>& bullets, sf::Vector2f playerPos) {
        mFireTimer -= deltaTime;
        if (mFireTimer > sf::Time::Zero) return;

        sf::Vector2f pos = getPosition();
        float baseRad = rt.spinDeg * 3.14159265f / 180.f;
        fireRing(bullets, pos, 18, 165.f, baseRad, Bullet::Style::EnemyRing);
        fireRing(bullets, pos, 12, 235.f, -baseRad * 1.35f, Bullet::Style::EnemyDiamond);
        fireAimedFan(bullets, pos, playerPos, 3, 0.16f, 320.f, Bullet::Style::EnemyNeedle, 2);

        rt.spinDeg += 18.f;
        mFireTimer = sf::seconds(0.36f);
    }

    void moveNonSpellA(PatternRuntime& rt, float time) {
        if (!rt.initialized) {
            rt.anchor = getPosition();
            rt.anchor.x = std::clamp(rt.anchor.x, 190.f, 410.f);
            rt.anchor.y = std::clamp(rt.anchor.y, 95.f, 135.f);
            rt.initialized = true;
        }

        float x = rt.anchor.x + std::sin(time * 1.20f) * 105.f;
        float y = rt.anchor.y + std::sin(time * 0.75f) * 22.f;
        setPosition(x, y);
        setVelocity(0.f, 0.f);
    }

    void moveSpellA(PatternRuntime& rt, float time) {
        if (!rt.initialized) {
            rt.anchor = getPosition();
            rt.anchor.x = std::clamp(rt.anchor.x, 240.f, 360.f);
            rt.anchor.y = std::clamp(rt.anchor.y, 95.f, 130.f);
            rt.initialized = true;
        }

        float x = rt.anchor.x + std::cos(time * 1.4f) * 120.f;
        float y = rt.anchor.y + 45.f + std::sin(time * 2.1f) * 36.f;
        setPosition(x, y);
        setVelocity(0.f, 0.f);
    }

    void moveNonSpellB(PatternRuntime& rt) {
        if (!rt.initialized) {
            rt.initialized = true;
            rt.moveState = 0;
            rt.volley = 0;
        }

        if (rt.moveState == 0) {
            moveTo(140.f, 105.f);
            rt.moveState = 1;
        } else if (rt.moveState == 2) {
            moveTo(460.f, 105.f);
            rt.moveState = 3;
        } else if (rt.moveState == 4) {
            moveTo(300.f, 135.f);
            rt.moveState = 5;
        }
    }

    void moveSpellB(PatternRuntime& rt, float time) {
        if (!rt.initialized) {
            rt.anchor = getPosition();
            rt.anchor.x = 300.f;
            rt.anchor.y = std::clamp(rt.anchor.y, 105.f, 140.f);
            rt.initialized = true;
        }

        float x = 300.f + std::sin(time * 0.95f) * 145.f;
        float y = rt.anchor.y + std::sin(time * 1.7f) * 20.f;
        setPosition(x, y);
        setVelocity(0.f, 0.f);
    }

public:
    Boss2(float x, float y) : Boss(x, y) {
        setAppearance(sf::Vector2f(90.f, 90.f), sf::Color(80, 120, 255));

        BossTransitionConfig transition = getTransitionConfig();
        transition.exitPause = sf::seconds(0.75f);
        transition.introPause = sf::seconds(1.15f);
        transition.repositionTarget = sf::Vector2f(300.f, 100.f);
        transition.repositionSpeed = 260.f;
        setTransitionConfig(transition);

        addPhase(900, NonSpellA, 65.f, 1300, SpellA, 60.f, "Illusion Sign: Lunar Prism");
        addPhase(1100, NonSpellB, 70.f, 1700, SpellB, 78.f, "Boundary Sign: Night Bird Domain");
    }

    void onPhaseBegin() override {
        mRuntime.clear();
        mLastPatternId = -1;
        mFireTimer = sf::seconds(1.1f);
    }

    void executePattern(int patternId, sf::Time deltaTime, std::vector<Bullet>& bullets, sf::Vector2f playerPos) override {
        PatternRuntime& rt = runtimeFor(patternId);

        switch (patternId) {
            case NonSpellA:
                resetForPatternSwitch(patternId, sf::seconds(0.9f));
                fireNonSpellA(rt, deltaTime, bullets, playerPos);
                break;
            case SpellA:
                resetForPatternSwitch(patternId, sf::seconds(0.7f));
                fireSpellA(rt, deltaTime, bullets, playerPos);
                break;
            case NonSpellB:
                resetForPatternSwitch(patternId, sf::seconds(0.8f));
                fireNonSpellB(rt, deltaTime, bullets, playerPos);
                break;
            case SpellB:
                resetForPatternSwitch(patternId, sf::seconds(0.55f));
                fireSpellB(rt, deltaTime, bullets, playerPos);
                break;
            default:
                break;
        }
    }

    void updateMovement(sf::Time deltaTime) override {
        Boss::updateMovement(deltaTime);
        if (mMovingToTarget || mIsTransitioning) return;
        if (mAttacks.empty() || mCurrentAttackIndex >= mAttacks.size()) return;

        int patternId = mAttacks[mCurrentAttackIndex].patternId;
        PatternRuntime& rt = runtimeFor(patternId);
        float t = mTimer.asSeconds();

        switch (patternId) {
            case NonSpellA:
                moveNonSpellA(rt, t);
                break;
            case SpellA:
                moveSpellA(rt, t);
                break;
            case NonSpellB:
                moveNonSpellB(rt);
                break;
            case SpellB:
                moveSpellB(rt, t);
                break;
            default:
                setVelocity(0.f, 0.f);
                break;
        }
    }

    DropData getPhaseDrops() const override {
        if (isSpellCardActive()) {
            return {14, 16, 3500};
        }
        return {5, 6, 1200};
    }
};

void Boss::setAppearance(const sf::Vector2f& size, const sf::Color& color) {
    mShape.setSize(size);
    mShape.setOrigin(size.x / 2.f, size.y / 2.f);
    mShape.setFillColor(color);
    
    // Update hitbox radius based on size (approximate)
    float radius = std::min(size.x, size.y) / 2.f;
    mHitbox.setRadius(radius);
    mHitbox.setOrigin(radius, radius);
}

std::unique_ptr<Boss> Boss::create(int bossId, float x, float y) {
    if (bossId == 1) {
        return std::make_unique<Boss1>(x, y);
    }
    else if (bossId == 2) {
        return std::make_unique<Boss2>(x, y);
    }
    
    // Default fallback
    return std::make_unique<Boss>(x, y);
}

void Boss::draw(sf::RenderWindow& window) const {
    window.draw(mShape);
    
    // Visual effect: Rotating ring
    static float rotation = 0.f;
    rotation += 2.f;
    
    float radius = 75.f;
    sf::CircleShape ring(radius);
    ring.setOrigin(radius, radius);
    ring.setPosition(getPosition());
    ring.setFillColor(sf::Color::Transparent);
    ring.setOutlineThickness(3.f);
    ring.setOutlineColor(sf::Color(255, 255, 255, 150)); // Semi-transparent white
    
    // Add some "spikes" or decoration to make rotation visible
    ring.setPointCount(6); // Hexagon ring looks cool rotating
    
    ring.setRotation(rotation);
    window.draw(ring);
}

void Boss::takeDamage(int damage) {
    if (mAttacks.empty() || mCurrentAttackIndex >= mAttacks.size()) return;
    if (mIsTransitioning) return; // Invulnerable during transition

    mAttacks[mCurrentAttackIndex].currentHp -= damage;
    
    if (mAttacks[mCurrentAttackIndex].currentHp <= 0) {
        beginTransitionToNextAttack();

        // Keep mHitpoints > 0 so Game doesn't destroy us immediately
        mHitpoints = 1; 
    } else {
        mHitpoints = mAttacks[mCurrentAttackIndex].currentHp;
    }
}

void Boss::beginTransitionToNextAttack() {
    onTransitionBegin(mCurrentAttackIndex, mCurrentAttackIndex + 1);

    mIsTransitioning = true;
    mPhaseFinished = true;
    mTransitionTimer = sf::Time::Zero;
    mTransitionPhase = TransitionPhase::ExitPause;
    mTransitionPreparedNextAttack = false;
    mMovingToTarget = false;
    setVelocity(0.f, 0.f);
}

void Boss::moveTo(float x, float y) {
    mTargetPos = sf::Vector2f(x, y);
    mMovingToTarget = true;
}

bool Boss::isSpellCardActive() const {
    if (mCurrentAttackIndex < mAttacks.size()) {
        return mAttacks[mCurrentAttackIndex].type == BossAttackType::SpellCard;
    }
    return false;
}

std::string Boss::getCurrentSpellName() const {
    if (mCurrentAttackIndex < mAttacks.size()) {
        return mAttacks[mCurrentAttackIndex].name;
    }
    return "";
}

float Boss::getHealthBarSplitPoint() const {
    return 0.3f; // SpellCard takes 30% of the bar (left side)
}

float Boss::getHealthPercentage() const {
    if (mAttacks.empty() || mCurrentAttackIndex >= mAttacks.size()) return 0.f;

    const auto& currentAttack = mAttacks[mCurrentAttackIndex];
    float splitPoint = getHealthBarSplitPoint(); // 0.3
    float nonSpellWidth = 1.0f - splitPoint; // 0.7

    if (currentAttack.type == BossAttackType::NonSpell) {
        // In NonSpell: Bar includes full SpellCard part + current NonSpell part
        float currentPct = static_cast<float>(currentAttack.currentHp) / currentAttack.maxHp;
        currentPct = std::clamp(currentPct, 0.f, 1.f);
        return splitPoint + (currentPct * nonSpellWidth);
    } else {
        // In SpellCard: Bar only includes current SpellCard part
        float currentPct = static_cast<float>(currentAttack.currentHp) / currentAttack.maxHp;
        currentPct = std::clamp(currentPct, 0.f, 1.f);
        return currentPct * splitPoint;
    }
}

bool Boss::checkPhaseCompletion() {
    if (mPhaseFinished) {
        mPhaseFinished = false;
        return true;
    }
    return false;
}

float Boss::getRemainingTime() const {
    if (mIsTransitioning) {
        if (mTransitionPhase == TransitionPhase::ExitPause) {
            return std::max(0.f, mTransitionConfig.exitPause.asSeconds() - mTransitionTimer.asSeconds());
        }
        if (mTransitionPhase == TransitionPhase::IntroPause) {
            return std::max(0.f, mTransitionConfig.introPause.asSeconds() - mTransitionTimer.asSeconds());
        }
        return 0.f;
    }

    if (mCurrentAttackIndex < mAttacks.size()) {
        return std::max(0.f, mAttacks[mCurrentAttackIndex].duration - mTimer.asSeconds());
    }
    return 0.f;
}

int Boss::getRemainingLives() const {
    if (mAttacks.empty()) return 0;
    // Count how many SpellCards are left including current
    int count = 0;
    for (size_t i = mCurrentAttackIndex; i < mAttacks.size(); ++i) {
        if (mAttacks[i].type == BossAttackType::SpellCard) {
            count++;
        }
    }
    // Return total remaining spell cards (lives) including the current one
    return count;
}

bool Boss::isTransitioning() const {
    return mIsTransitioning;
}

float Boss::getTransitionProgress() const {
    if (!mIsTransitioning) return 0.f;

    if (mTransitionPhase == TransitionPhase::ExitPause) {
        float denom = std::max(0.001f, mTransitionConfig.exitPause.asSeconds());
        return std::clamp(mTransitionTimer.asSeconds() / denom, 0.f, 1.f) * 0.25f;
    }
    if (mTransitionPhase == TransitionPhase::Reposition) {
        sf::Vector2f delta = mTargetPos - getPosition();
        float dist = std::sqrt(delta.x * delta.x + delta.y * delta.y);
        float span = std::max(20.f, std::sqrt((mTransitionConfig.repositionTarget.x - 300.f) * (mTransitionConfig.repositionTarget.x - 300.f)
                                             + (mTransitionConfig.repositionTarget.y - 100.f) * (mTransitionConfig.repositionTarget.y - 100.f)) + 180.f);
        float travelProgress = std::clamp(1.f - (dist / span), 0.f, 1.f);
        return 0.25f + travelProgress * 0.5f;
    }
    if (mTransitionPhase == TransitionPhase::IntroPause) {
        float denom = std::max(0.001f, mTransitionConfig.introPause.asSeconds());
        float local = std::clamp(mTransitionTimer.asSeconds() / denom, 0.f, 1.f);
        return 0.75f + local * 0.25f;
    }

    return 0.f;
}

const BossAttack* Boss::getCurrentAttack() const {
    if (mCurrentAttackIndex >= 0 && mCurrentAttackIndex < static_cast<int>(mAttacks.size())) {
        return &mAttacks[mCurrentAttackIndex];
    }
    return nullptr;
}

BossAttack* Boss::getCurrentAttackMutable() {
    if (mCurrentAttackIndex >= 0 && mCurrentAttackIndex < static_cast<int>(mAttacks.size())) {
        return &mAttacks[mCurrentAttackIndex];
    }
    return nullptr;
}
