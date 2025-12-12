#pragma once
#include "Entity.h"
#include "Bullet.h"
#include <vector>

class Enemy : public Entity {
public:
    enum Type {
        Basic,
        Fast,
        Tank
    };

    Enemy(Type type, float x, float y);
    
    virtual void update(sf::Time deltaTime) override;
    virtual void draw(sf::RenderWindow& window) const override;
    
    void tryShoot(sf::Time deltaTime, std::vector<Bullet>& bullets, sf::Vector2f playerPos);

    bool isDestroyed() const;
    void takeDamage(int damage);
    sf::FloatRect getBounds() const;

private:
    Type mType;
    sf::RectangleShape mShape;
    int mHitpoints;
    sf::Time mFireTimer;
};