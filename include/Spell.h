#pragma once
#include "Entity.h"

class Spell : public Entity {
public:
    Spell(float x, float y);
    
    virtual void update(sf::Time deltaTime) override;
    virtual void draw(sf::RenderWindow& window) const override;
    sf::FloatRect getBounds() const;
    bool isFinished() const;

private:
    sf::CircleShape mShape;
    float mGrowthRate;
    sf::Time mLifetime;
    sf::Time mAliveTime;
};
