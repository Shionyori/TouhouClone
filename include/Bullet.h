#pragma once
#include "Entity.h"

class Bullet : public Entity {
public:
    Bullet(sf::Vector2f position, sf::Vector2f velocity, bool isEnemy = false, int damage = 1);
    virtual void draw(sf::RenderWindow& window) const override;
    virtual void update(sf::Time deltaTime) override;
    
    // Override setPosition to update the shape
    void setPosition(float x, float y);
    void setPosition(sf::Vector2f position);

    sf::FloatRect getBounds() const;
    bool isEnemyBullet() const { return mIsEnemy; }
    int getDamage() const { return mDamage; }
    
    bool isActive() const { return mIsActive; }
    void destroy() { mIsActive = false; }

    bool isGrazed() const { return mIsGrazed; }
    void graze() { mIsGrazed = true; }

private:
    sf::CircleShape mShape;
    float mHitboxRadius;
    bool mIsEnemy;
    int mDamage;
    bool mIsActive;
    bool mIsGrazed;
};
