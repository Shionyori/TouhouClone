#pragma once
#include <SFML/Graphics.hpp>

class Entity {
public:
    Entity();
    virtual ~Entity();

    void setVelocity(sf::Vector2f velocity);
    void setVelocity(float vx, float vy);
    sf::Vector2f getVelocity() const;

    void setPosition(float x, float y);
    void setPosition(sf::Vector2f position);
    sf::Vector2f getPosition() const;

    virtual void update(sf::Time deltaTime);
    virtual void draw(sf::RenderWindow& window) const;

protected:
    sf::Sprite mSprite;
    sf::Vector2f mVelocity;
};
