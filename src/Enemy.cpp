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
, mFireTimer(sf::seconds(1.0f)) // Pre-warm timer so they shoot sooner after spawning
, mBurstShotsLeft(0)
, mState(Entering)
, mStateTimer(sf::Time::Zero)
, mHasAttacked(false)
, mSpiralAngle(0.f)
, mDifficultyScale(1.0f)
, mAttackPattern(AttackPattern::Down)
, mBulletStyle(Bullet::Style::EnemyOrb)
, mShotDamage(1)
, mUseTypeBehavior(false)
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
, mWaveInterval(sf::seconds(2.0f))
, mShotsPerBurst(3)
, mBurstInterval(sf::seconds(0.3f))
, mBulletSpeed(200.f)
, mMoveSpeedY(120.f)
, mStateMachineConfig()
, mCanAttack(true)
, mAutoRetreatEnabled(true)
, mRetreatTriggered(false)
, mLifeTimer(sf::Time::Zero)
, mAttackDuration(sf::seconds(8.0f))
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

    mHitpoints = 5;
    mWaveInterval = sf::seconds(1.2f);
    mShotsPerBurst = 2;
    mBurstInterval = sf::seconds(0.2f);
    mBulletSpeed = 220.f;
    mAttackPattern = AttackPattern::Down;
    mBulletStyle = Bullet::Style::EnemyOrb;
    mStateMachineConfig.enterDuration = sf::seconds(0.8f);
    mStateMachineConfig.attackDuration = sf::seconds(6.0f);
    mStateMachineConfig.retreatSpeedY = 240.f;
    mStateMachineConfig.stopDuringAttack = true;
    mStateMachineConfig.enableRetreat = true;

    mMoveSpeedY = 120.f;
    mState = Entering;
    mStateTimer = sf::Time::Zero;
    mCanAttack = false;
    setVelocity(0.f, mMoveSpeedY);
    mAttackDuration = mStateMachineConfig.attackDuration;
    mRetreatSpeed = mStateMachineConfig.retreatSpeedY;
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
            mBurstShotsLeft = 0;
            mFireTimer = sf::Time::Zero;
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

    mFireTimer += deltaTime;

    if (mCustomAttackBehavior) {
        mCustomAttackBehavior(*this, deltaTime, bullets, playerPos);
        return;
    }

    float clampedScale = std::clamp(mDifficultyScale, 0.8f, 2.0f);
    sf::Time effectiveWaveInterval = sf::seconds(std::max(0.05f, mWaveInterval.asSeconds() / clampedScale));
    sf::Time effectiveBurstInterval = mBurstInterval;
    if (mBurstInterval > sf::Time::Zero) {
        effectiveBurstInterval = sf::seconds(std::max(0.04f, mBurstInterval.asSeconds() / clampedScale));
    }
    float effectiveBulletSpeed = mBulletSpeed * (1.0f + 0.18f * (clampedScale - 1.0f));

    bool canStartBurst = true;

    if (mAttackPattern == AttackPattern::Spiral4 || mAttackPattern == AttackPattern::Ring8) {
        if (mFireTimer >= effectiveWaveInterval) {
            mFireTimer = sf::Time::Zero;

            int ways = (mAttackPattern == AttackPattern::Spiral4) ? 4 : 8;
            float rotationStep = (mAttackPattern == AttackPattern::Spiral4) ? 8.f : 5.f;
            for (int i = 0; i < ways; ++i) {
                float angleDeg = mSpiralAngle + (360.f / ways) * i;
                float rad = angleDeg * 3.14159265f / 180.f;
                sf::Vector2f velocity(std::cos(rad) * effectiveBulletSpeed, std::sin(rad) * effectiveBulletSpeed);
                bullets.emplace_back(getPosition(), velocity, true, mShotDamage, Bullet::Type::Straight, mBulletStyle);
            }

            mSpiralAngle += rotationStep;
            if (mSpiralAngle >= 360.f) mSpiralAngle -= 360.f;
        }
        return;
    }

    // Start a new burst (generic logic)
    if (canStartBurst && mBurstShotsLeft == 0 && mFireTimer >= effectiveWaveInterval) {
        mBurstShotsLeft = mShotsPerBurst;
        mFireTimer = sf::Time::Zero; // Reset for burst timing
    }

    // Process burst
    if (mBurstShotsLeft > 0) {
        if (mFireTimer >= effectiveBurstInterval) {
            mFireTimer = sf::Time::Zero; // Reset for next shot in burst
            mBurstShotsLeft--;

            sf::Vector2f pos = getPosition();

            if (mAttackPattern == AttackPattern::Down) {
                bullets.push_back(Bullet(pos, sf::Vector2f(0.f, effectiveBulletSpeed), true, mShotDamage, Bullet::Type::Straight, mBulletStyle));
            }
            else if (mAttackPattern == AttackPattern::Aimed) {
                float dx = playerPos.x - pos.x;
                float dy = playerPos.y - pos.y;
                float angle = std::atan2(dy, dx);
                float speed = effectiveBulletSpeed;
                bullets.push_back(Bullet(pos, sf::Vector2f(std::cos(angle) * speed, std::sin(angle) * speed), true, mShotDamage, Bullet::Type::Straight, mBulletStyle));
            }
            else if (mAttackPattern == AttackPattern::Spread3) {
                float speed = effectiveBulletSpeed;
                bullets.push_back(Bullet(pos, sf::Vector2f(0.f, speed), true, mShotDamage, Bullet::Type::Straight, mBulletStyle));
                bullets.push_back(Bullet(pos, sf::Vector2f(-speed * 0.5f, speed * 0.866f), true, mShotDamage, Bullet::Type::Straight, mBulletStyle));
                bullets.push_back(Bullet(pos, sf::Vector2f(speed * 0.5f, speed * 0.866f), true, mShotDamage, Bullet::Type::Straight, mBulletStyle));
            }
        }
    }
}

void Enemy::setDifficultyScale(float scale) {
    mDifficultyScale = scale;
}

void Enemy::setCombatConfig(const CombatConfig& config, bool disableTypeBehavior) {
    mHitpoints = std::max(1, config.hitpoints);
    mWaveInterval = std::max(sf::seconds(0.05f), config.waveInterval);
    mShotsPerBurst = std::max(1, config.shotsPerBurst);
    mBurstInterval = std::max(sf::Time::Zero, config.burstInterval);
    mBulletSpeed = std::max(10.f, config.bulletSpeed);
    mAttackPattern = config.attackPattern;
    mBulletStyle = config.bulletStyle;
    mShotDamage = std::max(1, config.shotDamage);
    mMoveSpeedY = config.moveSpeedY;
    if (!mUseWaypointPath) {
        setVelocity(0.f, mMoveSpeedY);
    }

    mState = Entering;
    mStateTimer = sf::Time::Zero;
    mCanAttack = false;
    mRetreatTriggered = false;
    mLifeTimer = sf::Time::Zero;
    mBurstShotsLeft = 0;

    if (disableTypeBehavior) {
        mUseTypeBehavior = false;
    }
}

Enemy::CombatConfig Enemy::getCombatConfig() const {
    CombatConfig config;
    config.hitpoints = mHitpoints;
    config.moveSpeedY = getVelocity().y;
    config.waveInterval = mWaveInterval;
    config.shotsPerBurst = mShotsPerBurst;
    config.burstInterval = mBurstInterval;
    config.bulletSpeed = mBulletSpeed;
    config.attackPattern = mAttackPattern;
    config.bulletStyle = mBulletStyle;
    config.shotDamage = mShotDamage;
    return config;
}

void Enemy::setAttackPattern(AttackPattern pattern) {
    mAttackPattern = pattern;
}

void Enemy::setBulletStyle(Bullet::Style style) {
    mBulletStyle = style;
}

void Enemy::setShotDamage(int damage) {
    mShotDamage = std::max(1, damage);
}

void Enemy::setCustomAttackBehavior(const AttackBehavior& behavior) {
    mCustomAttackBehavior = behavior;
    mUseTypeBehavior = false;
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
    mHasAttacked = false;
    mBurstShotsLeft = 0;
    mFireTimer = sf::seconds(0.2f);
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
    mAttackDuration = (attackDuration > sf::Time::Zero) ? attackDuration : sf::seconds(8.0f);
    mStateMachineConfig.attackDuration = mAttackDuration;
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
    mBurstShotsLeft = 0;
    mFireTimer = sf::Time::Zero;
    setVelocity(0.f, std::max(120.f, mRetreatSpeed));
}

void Enemy::forceAttackState() {
    mState = Hovering;
    mStateTimer = sf::Time::Zero;
    mRetreatTriggered = false;
    mCanAttack = true;
    mBurstShotsLeft = 0;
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

    mAttackDuration = mStateMachineConfig.attackDuration;
    mRetreatSpeed = mStateMachineConfig.retreatSpeedY;
    mAutoRetreatEnabled = mStateMachineConfig.enableRetreat;
}

Enemy::StateMachineConfig Enemy::getStateMachineConfig() const {
    return mStateMachineConfig;
}
