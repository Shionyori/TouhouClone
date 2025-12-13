#pragma once
#include "Entity.h"
#include "Bullet.h"
#include <vector>

class Enemy : public Entity {
public:
    enum Type {
        Basic,
        Fast,
        Tank,
        Elite
    };

    Enemy(Type type, float x, float y);
    
    virtual void update(sf::Time deltaTime) override;
    virtual void draw(sf::RenderWindow& window) const override;
    
    void tryShoot(sf::Time deltaTime, std::vector<Bullet>& bullets, sf::Vector2f playerPos);

    bool isDestroyed() const;
    void takeDamage(int damage);
    sf::FloatRect getBounds() const; // Returns hitbox bounds
    Type getType() const { return mType; }

private:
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
};