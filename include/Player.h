#pragma once
#include "Entity.h"

class Player : public Entity {
public:
    Player();
    virtual void draw(sf::RenderWindow& window) const override;
    virtual void update(sf::Time deltaTime) override;

private:
    sf::RectangleShape mShape;
};
