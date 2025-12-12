#pragma once
#include "Entity.h"

class Bullet : public Entity {
public:
    Bullet(sf::Vector2f position, sf::Vector2f velocity);
    virtual void draw(sf::RenderWindow& window) const override;
    virtual void update(sf::Time deltaTime) override;

private:
    sf::CircleShape mShape;
};
