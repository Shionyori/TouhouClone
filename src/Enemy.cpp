#include "Enemy.h"
#include <cmath>

Enemy::Enemy(Type type, float x, float y)
: mType(type)
, mHitpoints(1)
, mFireTimer(sf::seconds(1.0f)) // Pre-warm timer so they shoot sooner after spawning
, mBurstShotsLeft(0)
, mState(Entering)
, mStateTimer(sf::Time::Zero)
, mHasAttacked(false)
, mSpiralAngle(0.f)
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
        mHitpoints = 5;
        setVelocity(0.f, 100.f);
        mShape.setFillColor(sf::Color::Blue);

        mWaveInterval = sf::seconds(2.0f);
        mShotsPerBurst = 3;
        mBurstInterval = sf::seconds(0.3f);
        mBulletSpeed = 200.f;
    } else if (type == Sniper) {
        mHitpoints = 3;
        setVelocity(0.f, 200.f);
        mShape.setFillColor(sf::Color::Cyan);

        mWaveInterval = sf::seconds(9999.f); // Controlled by state machine
        mShotsPerBurst = 5;
        mBurstInterval = sf::seconds(0.2f);
        mBulletSpeed = 300.f;
    } else if (type == Tank) {
        mHitpoints = 30;
        setVelocity(0.f, 50.f);
        mShape.setFillColor(sf::Color::Magenta);
        mShape.setSize(sf::Vector2f(40.f, 40.f));
        mShape.setOrigin(20.f, 20.f);
        mHitbox.setRadius(25.f); // Larger hitbox for tank (50px diameter vs 40px visual)
        mHitbox.setOrigin(25.f, 25.f);

        mWaveInterval = sf::seconds(2.5f);
        mShotsPerBurst = 5;
        mBurstInterval = sf::seconds(0.2f);
        mBulletSpeed = 150.f;
    } else if (type == Elite) {
        mHitpoints = 100;
        setVelocity(0.f, 150.f);
        mShape.setFillColor(sf::Color::Yellow);
        mShape.setSize(sf::Vector2f(30.f, 30.f));
        mShape.setOrigin(15.f, 15.f);
        mHitbox.setRadius(20.f);
        mHitbox.setOrigin(20.f, 20.f);

        mWaveInterval = sf::seconds(0.05f);
        mShotsPerBurst = 1;
        mBurstInterval = sf::Time::Zero;
        mBulletSpeed = 180.f;
    }
}

void Enemy::update(sf::Time deltaTime) {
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
                float duration = distance / std::max(1.f, mWaypointSpeed);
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
                mWaypointHolding = true;
                mWaypointHoldTimer = sf::Time::Zero;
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
                setVelocity((delta / len) * mWaypointSpeed);
            } else {
                setVelocity(0.f, 0.f);
            }
        }

        mShape.setPosition(getPosition());
        mHitbox.setPosition(getPosition());
        return;
    }

    if (mType == Sniper) {
        if (mState == Entering) {
            // Move down until y > 100
            if (getPosition().y > 100.f) {
                mState = Hovering;
                setVelocity(0.f, 0.f);
                mStateTimer = sf::Time::Zero;
            }
        } else if (mState == Hovering) {
            mStateTimer += deltaTime;
            // Wait for attack to finish + some delay
            if (mHasAttacked && mBurstShotsLeft == 0 && mStateTimer > sf::seconds(1.0f)) {
                mState = Leaving;
                setVelocity(0.f, 200.f);
            }
        } else if (mState == Leaving) {
            // Just moving down
        }
    } else if (mType == Elite) {
        if (mState == Entering) {
            if (getPosition().y > 150.f) {
                mState = Hovering;
                setVelocity(0.f, 0.f);
                mStateTimer = sf::Time::Zero;
            }
        } else if (mState == Hovering) {
            mStateTimer += deltaTime;
            if (mStateTimer > sf::seconds(8.0f)) { // Stay for 8 seconds
                mState = Leaving;
                setVelocity(0.f, 200.f);
            }
        }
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
    mFireTimer += deltaTime;

    if (mType == Elite) {
        if (mUseWaypointPath || mState == Hovering) {
            // Fire every mWaveInterval (very fast stream)
            if (mFireTimer >= mWaveInterval) {
                mFireTimer = sf::Time::Zero;
                
                // Rotating geometric curve (Spiral)
                int ways = 4; 
                float speed = mBulletSpeed;
                
                for (int i = 0; i < ways; ++i) {
                    float angleDeg = mSpiralAngle + (360.f / ways) * i;
                    float rad = angleDeg * 3.14159265f / 180.f;
                    sf::Vector2f velocity(std::cos(rad) * speed, std::sin(rad) * speed);
                    bullets.emplace_back(getPosition(), velocity, true, 1, Bullet::Type::Straight, Bullet::Style::EnemyRing);
                }
                
                mSpiralAngle += 8.f; // Rotation speed
                if (mSpiralAngle >= 360.f) mSpiralAngle -= 360.f;
            }
        }
        return; // Elite uses custom shooting logic
    }

    // Sniper logic controlled by state machine
    if (mType == Sniper && !mUseWaypointPath) {
        if (mState == Hovering && !mHasAttacked && mStateTimer > sf::seconds(0.5f)) {
            mBurstShotsLeft = mShotsPerBurst;
            mFireTimer = sf::Time::Zero;
            mHasAttacked = true;
        }
    }

    // Start a new burst (Normal logic for non-Fast enemies)
    if ((mType != Sniper || mUseWaypointPath) && mBurstShotsLeft == 0 && mFireTimer >= mWaveInterval) {
        mBurstShotsLeft = mShotsPerBurst;
        mFireTimer = sf::Time::Zero; // Reset for burst timing
    }

    // Process burst
    if (mBurstShotsLeft > 0) {
        if (mFireTimer >= mBurstInterval) {
            mFireTimer = sf::Time::Zero; // Reset for next shot in burst
            mBurstShotsLeft--;

            sf::Vector2f pos = getPosition();

            if (mType == Basic) {
                // Shoot straight down
                bullets.push_back(Bullet(pos, sf::Vector2f(0.f, mBulletSpeed), true, 1, Bullet::Type::Straight, Bullet::Style::EnemyOrb));
            }
            else if (mType == Sniper) {
                // Aim at player
                float dx = playerPos.x - pos.x;
                float dy = playerPos.y - pos.y;
                float angle = std::atan2(dy, dx);
                float speed = mBulletSpeed;
                bullets.push_back(Bullet(pos, sf::Vector2f(std::cos(angle) * speed, std::sin(angle) * speed), true, 1, Bullet::Type::Straight, Bullet::Style::EnemyNeedle));
            }
            else if (mType == Tank) {
                // 3-way spread
                float speed = mBulletSpeed;
                // Center
                bullets.push_back(Bullet(pos, sf::Vector2f(0.f, speed), true, 1, Bullet::Type::Straight, Bullet::Style::EnemyDiamond));
                // Left diagonal (approx 30 degrees)
                bullets.push_back(Bullet(pos, sf::Vector2f(-speed * 0.5f, speed * 0.866f), true, 1, Bullet::Type::Straight, Bullet::Style::EnemyDiamond));
                // Right diagonal
                bullets.push_back(Bullet(pos, sf::Vector2f(speed * 0.5f, speed * 0.866f), true, 1, Bullet::Type::Straight, Bullet::Style::EnemyDiamond));
            }
        }
    }
}

void Enemy::setWaypointPath(const std::vector<sf::Vector2f>& waypoints, float speed, bool loop, sf::Time holdTime, bool easeInOut) {
    if (waypoints.empty()) return;

    mUseWaypointPath = true;
    mWaypointPath = waypoints;
    mCurrentWaypointIndex = 0;
    mWaypointSpeed = std::max(10.f, speed);
    mWaypointLoop = loop;
    mWaypointHoldTime = holdTime;
    mWaypointHoldTimer = sf::Time::Zero;
    mWaypointEaseInOut = easeInOut;
    mWaypointHolding = false;
    mWaypointSegmentActive = false;
    mWaypointSegmentElapsed = sf::Time::Zero;
    mState = Hovering;
    mHasAttacked = false;
    mBurstShotsLeft = 0;
    mFireTimer = sf::seconds(0.2f);
}

void Enemy::clearWaypointPath() {
    mUseWaypointPath = false;
    mWaypointPath.clear();
    mCurrentWaypointIndex = 0;
    mWaypointHoldTimer = sf::Time::Zero;
    mWaypointHolding = false;
    mWaypointSegmentActive = false;
    mWaypointSegmentElapsed = sf::Time::Zero;
}
