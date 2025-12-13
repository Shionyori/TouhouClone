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
    } else if (type == Fast) {
        mHitpoints = 3;
        setVelocity(0.f, 200.f);
        mShape.setFillColor(sf::Color::Cyan);
    } else if (type == Tank) {
        mHitpoints = 30;
        setVelocity(0.f, 50.f);
        mShape.setFillColor(sf::Color::Magenta);
        mShape.setSize(sf::Vector2f(40.f, 40.f));
        mShape.setOrigin(20.f, 20.f);
        mHitbox.setRadius(25.f); // Larger hitbox for tank (50px diameter vs 40px visual)
        mHitbox.setOrigin(25.f, 25.f);
    } else if (type == Elite) {
        mHitpoints = 100;
        setVelocity(0.f, 150.f); // Fast entry
        mShape.setFillColor(sf::Color::Yellow);
        mShape.setSize(sf::Vector2f(30.f, 30.f));
        mShape.setOrigin(15.f, 15.f);
        mHitbox.setRadius(20.f);
        mHitbox.setOrigin(20.f, 20.f);
    }
}

void Enemy::update(sf::Time deltaTime) {
    if (mType == Fast) {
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
        if (mState == Hovering) {
            // Fire every 0.05 seconds (very fast stream)
            if (mFireTimer >= sf::seconds(0.05f)) {
                mFireTimer = sf::Time::Zero;
                
                // Rotating geometric curve (Spiral)
                int ways = 4; 
                float speed = 180.f;
                
                for (int i = 0; i < ways; ++i) {
                    float angleDeg = mSpiralAngle + (360.f / ways) * i;
                    float rad = angleDeg * 3.14159265f / 180.f;
                    sf::Vector2f velocity(std::cos(rad) * speed, std::sin(rad) * speed);
                    bullets.emplace_back(getPosition(), velocity, true, 1);
                }
                
                mSpiralAngle += 8.f; // Rotation speed
                if (mSpiralAngle >= 360.f) mSpiralAngle -= 360.f;
            }
        }
        return; // Elite uses custom shooting logic
    }

    sf::Time waveInterval;
    sf::Time burstInterval = sf::seconds(0.3f); // Slower burst shots (increased interval)
    int shotsPerBurst = 3;

    if (mType == Basic) waveInterval = sf::seconds(2.0f);
    else if (mType == Fast) {
        // Fast enemy logic controlled by state machine
        if (mState == Hovering && !mHasAttacked && mStateTimer > sf::seconds(0.5f)) {
            mBurstShotsLeft = shotsPerBurst;
            mFireTimer = sf::Time::Zero;
            mHasAttacked = true;
        }
        // Disable normal wave interval logic for Fast
        waveInterval = sf::seconds(9999.f); 
    }
    else if (mType == Tank) {
        waveInterval = sf::seconds(2.5f);
        shotsPerBurst = 5;
    }

    // Start a new burst (Normal logic for non-Fast enemies)
    if (mType != Fast && mBurstShotsLeft == 0 && mFireTimer >= waveInterval) {
        mBurstShotsLeft = shotsPerBurst;
        mFireTimer = sf::Time::Zero; // Reset for burst timing
    }

    // Process burst
    if (mBurstShotsLeft > 0) {
        if (mFireTimer >= burstInterval) {
            mFireTimer = sf::Time::Zero; // Reset for next shot in burst
            mBurstShotsLeft--;

            sf::Vector2f pos = getPosition();

            if (mType == Basic) {
                // Shoot straight down
                bullets.push_back(Bullet(pos, sf::Vector2f(0.f, 200.f), true));
            }
            else if (mType == Fast) {
                // Aim at player
                float dx = playerPos.x - pos.x;
                float dy = playerPos.y - pos.y;
                float angle = std::atan2(dy, dx);
                float speed = 300.f;
                bullets.push_back(Bullet(pos, sf::Vector2f(std::cos(angle) * speed, std::sin(angle) * speed), true));
            }
            else if (mType == Tank) {
                // 3-way spread
                float speed = 150.f;
                // Center
                bullets.push_back(Bullet(pos, sf::Vector2f(0.f, speed), true));
                // Left diagonal (approx 30 degrees)
                bullets.push_back(Bullet(pos, sf::Vector2f(-speed * 0.5f, speed * 0.866f), true));
                // Right diagonal
                bullets.push_back(Bullet(pos, sf::Vector2f(speed * 0.5f, speed * 0.866f), true));
            }
        }
    }
}
