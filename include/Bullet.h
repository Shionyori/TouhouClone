#pragma once
#include "Entity.h"

class Bullet : public Entity {
public:
    Bullet(sf::Vector2f position, sf::Vector2f velocity, bool isEnemy = false);
    virtual void draw(sf::RenderWindow& window) const override;
    virtual void update(sf::Time deltaTime) override;
    sf::FloatRect getBounds() const;
    bool isEnemyBullet() const { return mIsEnemy; }

private:
    sf::CircleShape mShape;
    bool mIsEnemy;
};
