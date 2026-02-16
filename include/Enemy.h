#pragma once
#include "Entity.h"
#include "Bullet.h"
#include <vector>

class Enemy : public Entity {
public:
    enum Type {
        Basic,
        Sniper,
        Tank,
        Elite
    };

    Enemy(Type type, float x, float y);
    
    virtual void update(sf::Time deltaTime) override;
    virtual void draw(sf::RenderWindow& window) const override;
    virtual void drawHitbox(sf::RenderWindow& window) const;
    
    virtual void tryShoot(sf::Time deltaTime, std::vector<Bullet>& bullets, sf::Vector2f playerPos);

    void setWaypointPath(const std::vector<sf::Vector2f>& waypoints, float speed, bool loop, sf::Time holdTime = sf::Time::Zero, bool easeInOut = false);
    void clearWaypointPath();

    bool isDestroyed() const;
    virtual void takeDamage(int damage);
    sf::FloatRect getBounds() const; // Returns hitbox bounds
    Type getType() const { return mType; }

protected:
    Type mType;
    sf::RectangleShape mShape;
    sf::CircleShape mHitbox; // New hitbox
    int mHitpoints;
    
    // Shooting mechanism
    sf::Time mFireTimer;
    int mBurstShotsLeft;

    // State machine for Fast enemy
    enum State {
        Entering,
        Hovering,
        Leaving
    };
    State mState;
    sf::Time mStateTimer;
    bool mHasAttacked;
    float mSpiralAngle; // For Elite enemy pattern

    // Custom movement path
    bool mUseWaypointPath;
    std::vector<sf::Vector2f> mWaypointPath;
    std::size_t mCurrentWaypointIndex;
    float mWaypointSpeed;
    bool mWaypointLoop;
    sf::Time mWaypointHoldTime;
    sf::Time mWaypointHoldTimer;
    bool mWaypointEaseInOut;
    bool mWaypointHolding;
    bool mWaypointSegmentActive;
    sf::Vector2f mWaypointSegmentStart;
    sf::Vector2f mWaypointSegmentTarget;
    sf::Time mWaypointSegmentDuration;
    sf::Time mWaypointSegmentElapsed;

    // Shooting Configuration
    sf::Time mWaveInterval;   // Time between shooting waves (e.g. 2.0s)
    int mShotsPerBurst;       // Number of bullets per wave (e.g. 3)
    sf::Time mBurstInterval;  // Time between individual bullets in a wave (e.g. 0.1s)
    float mBulletSpeed;       // Speed of the bullets
};