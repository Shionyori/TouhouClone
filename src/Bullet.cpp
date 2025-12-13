#include "Bullet.h"

Bullet::Bullet(sf::Vector2f position, sf::Vector2f velocity, bool isEnemy) 
: mIsEnemy(isEnemy)
{
    setPosition(position);
    setVelocity(velocity);
    
    mShape.setRadius(5.f);
    if (mIsEnemy) {
        mShape.setFillColor(sf::Color::Red);
        mShape.setOutlineThickness(2.f);
        mShape.setOutlineColor(sf::Color(255, 200, 200)); // Light red/white outline
    } else {
        mShape.setFillColor(sf::Color::Yellow);
    }
    mShape.setOrigin(5.f, 5.f); // Center origin
    mShape.setPosition(position);
}

void Bullet::update(sf::Time deltaTime) {
    // Call base update to move logic (but base moves mSprite, so we need to move mShape too or instead)
    // Since Entity::update moves mSprite based on velocity, we can just do the same here manually
    // or update Entity to use a virtual move?
    
    // Let's just do manual movement here for simplicity since we are ignoring mSprite
    sf::Vector2f offset = getVelocity() * deltaTime.asSeconds();
    mShape.move(offset);
    
    // Update the Entity's position state as well, just in case
    Entity::setPosition(mShape.getPosition());
}

void Bullet::draw(sf::RenderWindow& window) const {
    window.draw(mShape);
}

sf::FloatRect Bullet::getBounds() const {
    return mShape.getGlobalBounds();
}
