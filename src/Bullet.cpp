#include "Bullet.h"

Bullet::Bullet(sf::Vector2f position, sf::Vector2f velocity, bool isEnemy, int damage, Type type) 
: mIsEnemy(isEnemy)
, mDamage(damage)
, mType(type)
, mIsActive(true)
, mIsGrazed(false)
, mHitboxRadius(2.f) // Smaller hitbox radius
{
    setPosition(position);
    setVelocity(velocity);
    
    mShape.setRadius(5.f);
    if (mIsEnemy) {
        mShape.setFillColor(sf::Color::Red);
        mShape.setOutlineThickness(2.f);
        mShape.setOutlineColor(sf::Color(255, 200, 200)); // Light red/white outline
    } else {
        if (mType == Type::Homing) {
            mShape.setFillColor(sf::Color(100, 255, 100, 200)); // Greenish for homing
        } else {
            mShape.setFillColor(sf::Color(255, 255, 150, 200)); // Pale yellow with slight transparency
        }
    }
    mShape.setOrigin(5.f, 5.f); // Center origin
    mShape.setPosition(position);
}

void Bullet::update(sf::Time deltaTime) {
    // Move the bullet according to its velocity
    sf::Vector2f offset = getVelocity() * deltaTime.asSeconds();
    mShape.move(offset);
    
    // Update the Entity's position state as well, just in case
    Entity::setPosition(mShape.getPosition());
}

void Bullet::draw(sf::RenderWindow& window) const {
    if (!mIsActive) return;
    window.draw(mShape);
}

sf::FloatRect Bullet::getBounds() const {
    // Return a smaller bounding box for collision detection
    sf::Vector2f pos = getPosition();
    return sf::FloatRect(pos.x - mHitboxRadius, pos.y - mHitboxRadius, mHitboxRadius * 2.f, mHitboxRadius * 2.f);
}

void Bullet::setPosition(float x, float y) {
    Entity::setPosition(x, y);
    mShape.setPosition(x, y);
}

void Bullet::setPosition(sf::Vector2f position) {
    Entity::setPosition(position);
    mShape.setPosition(position);
}

