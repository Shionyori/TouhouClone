#include "Enemy.h"
#include <cmath>
#include <algorithm>

namespace {
sf::Vector2f cardinalSpline(const sf::Vector2f& p0, const sf::Vector2f& p1, const sf::Vector2f& p2, const sf::Vector2f& p3, float t, float tension) {
    float clampedTension = std::clamp(tension, 0.f, 1.f);
    float tangentScale = (1.f - clampedTension) * 0.5f;
    sf::Vector2f m1 = (p2 - p0) * tangentScale;
    sf::Vector2f m2 = (p3 - p1) * tangentScale;

    float t2 = t * t;
    float t3 = t2 * t;

    float h00 = 2.f * t3 - 3.f * t2 + 1.f;
    float h10 = t3 - 2.f * t2 + t;
    float h01 = -2.f * t3 + 3.f * t2;
    float h11 = t3 - t2;

    return h00 * p1 + h10 * m1 + h01 * p2 + h11 * m2;
}

std::vector<sf::Vector2f> buildCurveSamples(const std::vector<sf::Vector2f>& waypoints, float tension) {
    if (waypoints.size() < 3) {
        return waypoints;
    }

    constexpr int samplesPerSegment = 8;
    std::vector<sf::Vector2f> sampled;
    sampled.reserve((waypoints.size() - 1) * samplesPerSegment + 1);
    sampled.push_back(waypoints.front());

    for (std::size_t i = 0; i + 1 < waypoints.size(); ++i) {
        const sf::Vector2f& p0 = (i == 0) ? waypoints[i] : waypoints[i - 1];
        const sf::Vector2f& p1 = waypoints[i];
        const sf::Vector2f& p2 = waypoints[i + 1];
        const sf::Vector2f& p3 = (i + 2 < waypoints.size()) ? waypoints[i + 2] : waypoints[i + 1];

        for (int s = 1; s <= samplesPerSegment; ++s) {
            float t = static_cast<float>(s) / static_cast<float>(samplesPerSegment);
            sampled.push_back(cardinalSpline(p0, p1, p2, p3, t, tension));
        }
    }

    return sampled;
}

float getProfileValueOrDefault(const std::vector<float>& values, std::size_t index, float defaultValue) {
    if (index < values.size()) {
        return values[index];
    }
    return defaultValue;
}
}

Enemy::Enemy(Type type, float x, float y)
: mType(type)
, mHitpoints(1)
, mFireTimer(sf::seconds(1.0f))
, mState(Entering)
, mStateTimer(sf::Time::Zero)
, mDifficultyScale(1.0f)
, mUseWaypointPath(false)
, mCurrentWaypointIndex(0)
, mWaypointSpeed(0.f)
, mWaypointLoop(false)
, mWaypointHoldTime(sf::Time::Zero)
, mWaypointHoldTimer(sf::Time::Zero)
, mWaypointEaseInOut(false)
, mWaypointHolding(false)
, mWaypointSegmentActive(false)
, mWaypointSegmentStart(0.f, 0.f)
, mWaypointSegmentTarget(0.f, 0.f)
, mWaypointSegmentDuration(sf::seconds(0.01f))
, mWaypointSegmentElapsed(sf::Time::Zero)
, mModelConfig()
, mMoveSpeedY(120.f)
, mStateMachineConfig()
, mCanAttack(true)
, mAutoRetreatEnabled(true)
, mRetreatTriggered(false)
, mRetreatSpeed(240.f)
, mScriptTag("")
{
    setPosition(x, y);
    
    mShape.setSize(sf::Vector2f(20.f, 20.f));
    mShape.setOrigin(10.f, 10.f);
    mShape.setPosition(x, y);
    mShape.setOutlineThickness(2.f);
    mShape.setOutlineColor(sf::Color(255, 255, 255, 200)); // Light/White outline

    // Hitbox setup (larger for better hit registration)
    mHitbox.setRadius(15.f); // 30px diameter vs 20px visual (generous hitbox)
    mHitbox.setOrigin(15.f, 15.f);
    mHitbox.setPosition(x, y);
    // mHitbox.setFillColor(sf::Color::Red); // Debug visualization

    if (type == Basic) {
        mShape.setFillColor(sf::Color::Blue);
    } else if (type == Sniper) {
        mShape.setFillColor(sf::Color::Cyan);
    } else if (type == Tank) {
        mShape.setFillColor(sf::Color::Magenta);
        mShape.setSize(sf::Vector2f(40.f, 40.f));
        mShape.setOrigin(20.f, 20.f);
        mHitbox.setRadius(25.f); // Larger hitbox for tank (50px diameter vs 40px visual)
        mHitbox.setOrigin(25.f, 25.f);
    } else if (type == Elite) {
        mShape.setFillColor(sf::Color::Yellow);
        mShape.setSize(sf::Vector2f(30.f, 30.f));
        mShape.setOrigin(15.f, 15.f);
        mHitbox.setRadius(20.f);
        mHitbox.setOrigin(20.f, 20.f);
    }

    mModelConfig.hitpoints = 5;
    mModelConfig.moveSpeedY = 120.f;
    mHitpoints = mModelConfig.hitpoints;
    mStateMachineConfig.enterDuration = sf::seconds(0.8f);
    mStateMachineConfig.attackDuration = sf::seconds(6.0f);
    mStateMachineConfig.retreatSpeedY = 240.f;
    mStateMachineConfig.stopDuringAttack = true;
    mStateMachineConfig.enableRetreat = true;

    mMoveSpeedY = mModelConfig.moveSpeedY;
    mState = Entering;
    mStateTimer = sf::Time::Zero;
    mCanAttack = false;
    setVelocity(0.f, mMoveSpeedY);
    mRetreatSpeed = mStateMachineConfig.retreatSpeedY;

    ShotEmitterConfig defaultEmitter;
    defaultEmitter.name = "default";
    defaultEmitter.pattern = AttackPattern::Down;
    defaultEmitter.waveInterval = sf::seconds(1.2f);
    defaultEmitter.shotsPerBurst = 2;
    defaultEmitter.burstInterval = sf::seconds(0.2f);
    defaultEmitter.bulletSpeed = 220.f;
    defaultEmitter.bulletStyle = Bullet::Style::EnemyOrb;
    defaultEmitter.shotDamage = 1;
    defaultEmitter.spreadDegrees = 30.f;
    defaultEmitter.ringWays = 8;
    defaultEmitter.rotationStepDegrees = 8.f;
    defaultEmitter.enabled = true;
    addShotEmitter(defaultEmitter);
}

void Enemy::update(sf::Time deltaTime) {
    if (mState == Entering) {
        mStateTimer += deltaTime;

        if (!mUseWaypointPath) {
            setVelocity(0.f, mMoveSpeedY);
        }

        if (mStateTimer >= mStateMachineConfig.enterDuration) {
            mState = Hovering;
            mStateTimer = sf::Time::Zero;
            mCanAttack = true;
            if (mStateMachineConfig.stopDuringAttack && !mUseWaypointPath) {
                setVelocity(0.f, 0.f);
            }
        }
    } else if (mState == Hovering) {
        const bool pauseRetreatTimerForChoreography = (mUseWaypointPath && !mWaypointLoop);
        if (!pauseRetreatTimerForChoreography) {
            mStateTimer += deltaTime;
        }

        if (mAutoRetreatEnabled && mStateMachineConfig.enableRetreat && !mRetreatTriggered && mStateTimer >= mStateMachineConfig.attackDuration) {
            mRetreatTriggered = true;
            mCanAttack = false;
            clearWaypointPath();
            mState = Leaving;
            mStateTimer = sf::Time::Zero;
            for (auto& emitter : mShotEmitters) {
                emitter.burstShotsLeft = 0;
                emitter.fireTimer = sf::Time::Zero;
            }
            setVelocity(0.f, std::max(120.f, mRetreatSpeed));
        }
    } else if (mState == Leaving) {
        setVelocity(0.f, std::max(120.f, mRetreatSpeed));
    }

    if (mUseWaypointPath && !mWaypointPath.empty()) {
        if (mWaypointHolding) {
            mWaypointHoldTimer += deltaTime;
            if (mWaypointHoldTimer >= mWaypointHoldTime) {
                mWaypointHolding = false;
                mWaypointHoldTimer = sf::Time::Zero;
                if (mCurrentWaypointIndex + 1 < mWaypointPath.size()) {
                    ++mCurrentWaypointIndex;
                } else if (mWaypointLoop) {
                    mCurrentWaypointIndex = 0;
                } else {
                    mUseWaypointPath = false;
                }
            }
        }

        if (mUseWaypointPath && !mWaypointHolding) {
            if (!mWaypointSegmentActive) {
                mWaypointSegmentStart = getPosition();
                mWaypointSegmentTarget = mWaypointPath[mCurrentWaypointIndex];
                sf::Vector2f delta = mWaypointSegmentTarget - mWaypointSegmentStart;
                float distance = std::sqrt(delta.x * delta.x + delta.y * delta.y);
                float segmentSpeed = std::max(10.f, getProfileValueOrDefault(mWaypointSegmentSpeeds, mCurrentWaypointIndex, mWaypointSpeed));
                float duration = distance / std::max(1.f, segmentSpeed);
                mWaypointSegmentDuration = sf::seconds(std::max(0.01f, duration));
                mWaypointSegmentElapsed = sf::Time::Zero;
                mWaypointSegmentActive = true;
            }

            mWaypointSegmentElapsed += deltaTime;
            float t = std::min(1.f, mWaypointSegmentElapsed.asSeconds() / mWaypointSegmentDuration.asSeconds());
            float k = t;
            if (mWaypointEaseInOut) {
                k = t * t * (3.f - 2.f * t); // smoothstep
            }

            sf::Vector2f pos = mWaypointSegmentStart + (mWaypointSegmentTarget - mWaypointSegmentStart) * k;
            setPosition(pos);

            if (t >= 1.f) {
                setPosition(mWaypointSegmentTarget);
                mWaypointSegmentActive = false;
                float segmentHoldSec = std::max(0.f, getProfileValueOrDefault(mWaypointSegmentHoldsSec, mCurrentWaypointIndex, mWaypointHoldTime.asSeconds()));
                sf::Time activeHoldTime = sf::seconds(segmentHoldSec);
                if (activeHoldTime > sf::Time::Zero) {
                    mWaypointHolding = true;
                    mWaypointHoldTimer = sf::Time::Zero;
                    mWaypointHoldTime = activeHoldTime;
                } else {
                    mWaypointHolding = false;
                    mWaypointHoldTimer = sf::Time::Zero;
                    if (mCurrentWaypointIndex + 1 < mWaypointPath.size()) {
                        ++mCurrentWaypointIndex;
                    } else if (mWaypointLoop) {
                        mCurrentWaypointIndex = 0;
                    } else {
                        mUseWaypointPath = false;
                    }
                }
            }
        }

        if (!mUseWaypointPath) {
            setVelocity(0.f, 0.f);
        } else if (mWaypointHolding) {
            setVelocity(0.f, 0.f);
        } else if (mWaypointSegmentActive) {
            sf::Vector2f delta = mWaypointSegmentTarget - mWaypointSegmentStart;
            float len = std::sqrt(delta.x * delta.x + delta.y * delta.y);
            if (len > 0.0001f) {
                float segmentSpeed = std::max(10.f, getProfileValueOrDefault(mWaypointSegmentSpeeds, mCurrentWaypointIndex, mWaypointSpeed));
                setVelocity((delta / len) * segmentSpeed);
            } else {
                setVelocity(0.f, 0.f);
            }
        }

        mShape.setPosition(getPosition());
        mHitbox.setPosition(getPosition());
        return;
    }

    Entity::update(deltaTime);
    mShape.setPosition(getPosition());
    mHitbox.setPosition(getPosition());
}

void Enemy::draw(sf::RenderWindow& window) const {
    window.draw(mShape);
}

void Enemy::drawHitbox(sf::RenderWindow& window) const {
    window.draw(mHitbox);
}

bool Enemy::isDestroyed() const {
    return mHitpoints <= 0;
}

void Enemy::takeDamage(int damage) {
    mHitpoints -= damage;
}

sf::FloatRect Enemy::getBounds() const {
    return mHitbox.getGlobalBounds();
}

void Enemy::tryShoot(sf::Time deltaTime, std::vector<Bullet>& bullets, sf::Vector2f playerPos) {
    if (!mCanAttack) {
        return;
    }

    if (mCustomAttackBehavior) {
        mCustomAttackBehavior(*this, deltaTime, bullets, playerPos);
        return;
    }

    if (mShotEmitters.empty()) {
        return;
    }

    float clampedScale = std::clamp(mDifficultyScale, 0.8f, 2.0f);
    sf::Vector2f pos = getPosition();
    for (auto& emitter : mShotEmitters) {
        if (!emitter.config.enabled) continue;

        emitter.fireTimer += deltaTime;

        sf::Time effectiveWaveInterval = sf::seconds(std::max(0.05f, emitter.config.waveInterval.asSeconds() / clampedScale));
        sf::Time effectiveBurstInterval = emitter.config.burstInterval;
        if (emitter.config.burstInterval > sf::Time::Zero) {
            effectiveBurstInterval = sf::seconds(std::max(0.04f, emitter.config.burstInterval.asSeconds() / clampedScale));
        }
        float effectiveBulletSpeed = std::max(10.f, emitter.config.bulletSpeed) * (1.0f + 0.18f * (clampedScale - 1.0f));

        if (emitter.config.pattern == AttackPattern::Spiral4 || emitter.config.pattern == AttackPattern::Ring8) {
            if (emitter.fireTimer >= effectiveWaveInterval) {
                emitter.fireTimer = sf::Time::Zero;

                int ways = (emitter.config.pattern == AttackPattern::Spiral4) ? 4 : std::max(1, emitter.config.ringWays);
                float rotationStep = emitter.config.rotationStepDegrees;

                for (int i = 0; i < ways; ++i) {
                    float angleDeg = emitter.phaseAngle + (360.f / static_cast<float>(ways)) * static_cast<float>(i);
                    float rad = angleDeg * 3.14159265f / 180.f;
                    sf::Vector2f velocity(std::cos(rad) * effectiveBulletSpeed, std::sin(rad) * effectiveBulletSpeed);
                    bullets.emplace_back(pos, velocity, true, std::max(1, emitter.config.shotDamage), Bullet::Type::Straight, emitter.config.bulletStyle);
                }

                emitter.phaseAngle += rotationStep;
                while (emitter.phaseAngle >= 360.f) emitter.phaseAngle -= 360.f;
            }
            continue;
        }

        if (emitter.burstShotsLeft == 0 && emitter.fireTimer >= effectiveWaveInterval) {
            emitter.burstShotsLeft = std::max(1, emitter.config.shotsPerBurst);
            emitter.fireTimer = sf::Time::Zero;
        }

        if (emitter.burstShotsLeft > 0 && emitter.fireTimer >= effectiveBurstInterval) {
            emitter.fireTimer = sf::Time::Zero;
            emitter.burstShotsLeft--;

            if (emitter.config.pattern == AttackPattern::Down) {
                bullets.emplace_back(pos, sf::Vector2f(0.f, effectiveBulletSpeed), true, std::max(1, emitter.config.shotDamage), Bullet::Type::Straight, emitter.config.bulletStyle);
            }
            else if (emitter.config.pattern == AttackPattern::Aimed) {
                float dx = playerPos.x - pos.x;
                float dy = playerPos.y - pos.y;
                float angle = std::atan2(dy, dx);
                bullets.emplace_back(pos, sf::Vector2f(std::cos(angle) * effectiveBulletSpeed, std::sin(angle) * effectiveBulletSpeed), true, std::max(1, emitter.config.shotDamage), Bullet::Type::Straight, emitter.config.bulletStyle);
            }
            else if (emitter.config.pattern == AttackPattern::FixedFan || emitter.config.pattern == AttackPattern::AimedFan) {
                sf::Vector2f target = (emitter.config.pattern == AttackPattern::AimedFan)
                    ? playerPos
                    : sf::Vector2f(emitter.config.targetX, emitter.config.targetY);

                sf::Vector2f dir = target - pos;
                float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
                if (len <= 0.0001f) {
                    dir = sf::Vector2f(0.f, 1.f);
                } else {
                    dir /= len;
                }

                float baseAngle = std::atan2(dir.y, dir.x);
                int fanCount = std::max(1, emitter.config.shotsPerBurst);
                float spreadRad = std::max(0.f, emitter.config.spreadDegrees) * 3.14159265f / 180.f;
                float startOffset = -spreadRad * 0.5f;
                float step = (fanCount == 1) ? 0.f : spreadRad / static_cast<float>(fanCount - 1);
                for (int i = 0; i < fanCount; ++i) {
                    float angle = baseAngle + startOffset + step * static_cast<float>(i);
                    bullets.emplace_back(pos, sf::Vector2f(std::cos(angle) * effectiveBulletSpeed, std::sin(angle) * effectiveBulletSpeed), true, std::max(1, emitter.config.shotDamage), Bullet::Type::Straight, emitter.config.bulletStyle);
                }
            }
            else if (emitter.config.pattern == AttackPattern::Spread3) {
                float spreadRad = std::max(0.f, emitter.config.spreadDegrees) * 3.14159265f / 180.f;
                float baseAngle = 3.14159265f * 0.5f;
                float start = baseAngle - spreadRad * 0.5f;
                float step = spreadRad * 0.5f;
                for (int i = 0; i < 3; ++i) {
                    float angle = start + step * static_cast<float>(i);
                    bullets.emplace_back(pos, sf::Vector2f(std::cos(angle) * effectiveBulletSpeed, std::sin(angle) * effectiveBulletSpeed), true, std::max(1, emitter.config.shotDamage), Bullet::Type::Straight, emitter.config.bulletStyle);
                }
            }
        }
    }
}

void Enemy::setDifficultyScale(float scale) {
    mDifficultyScale = scale;
}

void Enemy::setModelConfig(const ModelConfig& config) {
    mModelConfig.hitpoints = std::max(1, config.hitpoints);
    mModelConfig.moveSpeedY = config.moveSpeedY;
    mHitpoints = mModelConfig.hitpoints;
    mMoveSpeedY = mModelConfig.moveSpeedY;

    if (!mUseWaypointPath) {
        setVelocity(0.f, mMoveSpeedY);
    }

    mState = Entering;
    mStateTimer = sf::Time::Zero;
    mCanAttack = false;
    mRetreatTriggered = false;
}

Enemy::ModelConfig Enemy::getModelConfig() const {
    return mModelConfig;
}

void Enemy::setCombatConfig(const CombatConfig& config, bool disableTypeBehavior) {
    ModelConfig modelConfig;
    modelConfig.hitpoints = config.hitpoints;
    modelConfig.moveSpeedY = config.moveSpeedY;
    setModelConfig(modelConfig);

    clearShotEmitters();
    ShotEmitterConfig defaultEmitter;
    defaultEmitter.name = "default";
    defaultEmitter.pattern = config.attackPattern;
    defaultEmitter.waveInterval = std::max(sf::seconds(0.05f), config.waveInterval);
    defaultEmitter.shotsPerBurst = std::max(1, config.shotsPerBurst);
    defaultEmitter.burstInterval = std::max(sf::Time::Zero, config.burstInterval);
    defaultEmitter.bulletSpeed = std::max(10.f, config.bulletSpeed);
    defaultEmitter.bulletStyle = config.bulletStyle;
    defaultEmitter.shotDamage = std::max(1, config.shotDamage);
    defaultEmitter.enabled = true;
    addShotEmitter(defaultEmitter);

    (void)disableTypeBehavior;
}

Enemy::CombatConfig Enemy::getCombatConfig() const {
    CombatConfig config;
    config.hitpoints = mModelConfig.hitpoints;
    config.moveSpeedY = mModelConfig.moveSpeedY;
    if (!mShotEmitters.empty()) {
        const ShotEmitterConfig& emitter = mShotEmitters.front().config;
        config.waveInterval = emitter.waveInterval;
        config.shotsPerBurst = emitter.shotsPerBurst;
        config.burstInterval = emitter.burstInterval;
        config.bulletSpeed = emitter.bulletSpeed;
        config.attackPattern = emitter.pattern;
        config.bulletStyle = emitter.bulletStyle;
        config.shotDamage = emitter.shotDamage;
    }
    return config;
}

void Enemy::setAttackPattern(AttackPattern pattern) {
    if (mShotEmitters.empty()) {
        ShotEmitterConfig defaultEmitter;
        defaultEmitter.pattern = pattern;
        addShotEmitter(defaultEmitter);
    }
    mShotEmitters.front().config.pattern = pattern;
}

void Enemy::setBulletStyle(Bullet::Style style) {
    if (mShotEmitters.empty()) {
        ShotEmitterConfig defaultEmitter;
        defaultEmitter.bulletStyle = style;
        addShotEmitter(defaultEmitter);
    }
    mShotEmitters.front().config.bulletStyle = style;
}

void Enemy::setShotDamage(int damage) {
    int clampedDamage = std::max(1, damage);
    if (mShotEmitters.empty()) {
        ShotEmitterConfig defaultEmitter;
        defaultEmitter.shotDamage = clampedDamage;
        addShotEmitter(defaultEmitter);
    }
    mShotEmitters.front().config.shotDamage = clampedDamage;
}

void Enemy::clearShotEmitters() {
    mShotEmitters.clear();
}

void Enemy::addShotEmitter(const ShotEmitterConfig& config) {
    ShotEmitterRuntime runtime;
    runtime.config = config;
    runtime.config.name = runtime.config.name.empty() ? "emitter" : runtime.config.name;
    runtime.config.waveInterval = sf::seconds(std::max(0.05f, runtime.config.waveInterval.asSeconds()));
    runtime.config.shotsPerBurst = std::max(1, runtime.config.shotsPerBurst);
    runtime.config.burstInterval = sf::seconds(std::max(0.f, runtime.config.burstInterval.asSeconds()));
    runtime.config.bulletSpeed = std::max(10.f, runtime.config.bulletSpeed);
    runtime.config.shotDamage = std::max(1, runtime.config.shotDamage);
    runtime.config.ringWays = std::max(1, runtime.config.ringWays);
    runtime.fireTimer = sf::seconds(runtime.config.waveInterval.asSeconds() * 0.8f);
    runtime.burstShotsLeft = 0;
    runtime.phaseAngle = 0.f;
    mShotEmitters.push_back(runtime);
}

std::size_t Enemy::getShotEmitterCount() const {
    return mShotEmitters.size();
}

bool Enemy::setShotEmitterEnabled(const std::string& name, bool enabled) {
    bool changed = false;
    for (auto& emitter : mShotEmitters) {
        if (emitter.config.name != name) continue;
        emitter.config.enabled = enabled;
        emitter.burstShotsLeft = 0;
        emitter.fireTimer = sf::Time::Zero;
        changed = true;
    }
    return changed;
}

bool Enemy::setAllShotEmittersEnabled(bool enabled) {
    if (mShotEmitters.empty()) return false;
    for (auto& emitter : mShotEmitters) {
        emitter.config.enabled = enabled;
        emitter.burstShotsLeft = 0;
        emitter.fireTimer = sf::Time::Zero;
    }
    return true;
}

void Enemy::setCustomAttackBehavior(const AttackBehavior& behavior) {
    mCustomAttackBehavior = behavior;
    mState = Hovering;
}

void Enemy::clearCustomAttackBehavior() {
    mCustomAttackBehavior = nullptr;
}

void Enemy::setWaypointPath(const std::vector<sf::Vector2f>& waypoints, float speed, bool loop, sf::Time holdTime, bool easeInOut, bool useCurve, float curveTension) {
    if (waypoints.empty()) return;

    mUseWaypointPath = true;
    mWaypointPath = (useCurve ? buildCurveSamples(waypoints, curveTension) : waypoints);
    mCurrentWaypointIndex = 0;
    mWaypointSpeed = std::max(10.f, speed);
    mWaypointLoop = loop;
    mWaypointHoldTime = useCurve ? sf::Time::Zero : holdTime;
    mWaypointHoldTimer = sf::Time::Zero;
    mWaypointEaseInOut = (easeInOut && !useCurve);
    mWaypointHolding = false;
    mWaypointSegmentActive = false;
    mWaypointSegmentElapsed = sf::Time::Zero;
    mWaypointSegmentSpeeds.clear();
    mWaypointSegmentHoldsSec.clear();
    mState = Hovering;
    mStateTimer = sf::Time::Zero;
    mCanAttack = true;
    for (auto& emitter : mShotEmitters) {
        emitter.burstShotsLeft = 0;
        emitter.fireTimer = sf::seconds(0.2f);
    }
}

void Enemy::setWaypointPathWithProfile(const std::vector<sf::Vector2f>& waypoints, const std::vector<float>& segmentSpeeds, const std::vector<float>& segmentHoldsSec, bool loop, bool easeInOut, bool useCurve, float curveTension) {
    if (waypoints.empty()) return;

    float fallbackSpeed = 160.f;
    if (!segmentSpeeds.empty()) {
        fallbackSpeed = std::max(10.f, segmentSpeeds.front());
    }

    setWaypointPath(waypoints, fallbackSpeed, loop, sf::Time::Zero, easeInOut, useCurve, curveTension);
    mWaypointSegmentSpeeds = segmentSpeeds;
    mWaypointSegmentHoldsSec = segmentHoldsSec;
}

void Enemy::clearWaypointPath() {
    mUseWaypointPath = false;
    mWaypointPath.clear();
    mCurrentWaypointIndex = 0;
    mWaypointHoldTimer = sf::Time::Zero;
    mWaypointHolding = false;
    mWaypointSegmentActive = false;
    mWaypointSegmentElapsed = sf::Time::Zero;
    mWaypointSegmentSpeeds.clear();
    mWaypointSegmentHoldsSec.clear();
}

void Enemy::setAutoRetreat(sf::Time attackDuration, float leaveSpeed, bool enabled) {
    mAutoRetreatEnabled = enabled;
    mStateMachineConfig.attackDuration = (attackDuration > sf::Time::Zero) ? attackDuration : sf::seconds(8.0f);
    mRetreatSpeed = std::max(60.f, leaveSpeed);
    mStateMachineConfig.retreatSpeedY = mRetreatSpeed;
    mStateMachineConfig.enableRetreat = enabled;

    if (!enabled) {
        mRetreatTriggered = false;
    }
}

void Enemy::disableAutoRetreat() {
    setAutoRetreat(sf::seconds(8.0f), mRetreatSpeed, false);
}

void Enemy::forceRetreat() {
    mRetreatTriggered = true;
    mCanAttack = false;
    clearWaypointPath();
    mState = Leaving;
    mStateTimer = sf::Time::Zero;
    for (auto& emitter : mShotEmitters) {
        emitter.burstShotsLeft = 0;
        emitter.fireTimer = sf::Time::Zero;
    }
    setVelocity(0.f, std::max(120.f, mRetreatSpeed));
}

void Enemy::forceAttackState() {
    mState = Hovering;
    mStateTimer = sf::Time::Zero;
    mRetreatTriggered = false;
    mCanAttack = true;
    for (auto& emitter : mShotEmitters) {
        emitter.burstShotsLeft = 0;
        emitter.fireTimer = sf::Time::Zero;
    }
    if (mStateMachineConfig.stopDuringAttack && !mUseWaypointPath) {
        setVelocity(0.f, 0.f);
    }
}

void Enemy::setScriptTag(const std::string& tag) {
    mScriptTag = tag;
}

const std::string& Enemy::getScriptTag() const {
    return mScriptTag;
}

void Enemy::setStateMachineConfig(const StateMachineConfig& config) {
    mStateMachineConfig = config;
    if (mStateMachineConfig.enterDuration < sf::Time::Zero) {
        mStateMachineConfig.enterDuration = sf::Time::Zero;
    }
    if (mStateMachineConfig.attackDuration <= sf::Time::Zero) {
        mStateMachineConfig.attackDuration = sf::seconds(0.01f);
    }
    mStateMachineConfig.retreatSpeedY = std::max(60.f, mStateMachineConfig.retreatSpeedY);

    mRetreatSpeed = mStateMachineConfig.retreatSpeedY;
    mAutoRetreatEnabled = mStateMachineConfig.enableRetreat;
}

Enemy::StateMachineConfig Enemy::getStateMachineConfig() const {
    return mStateMachineConfig;
}
