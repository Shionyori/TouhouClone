#include "Entity.h"

Entity::Entity() : mVelocity(0.f, 0.f) {
}

Entity::~Entity() {
}

void Entity::setVelocity(sf::Vector2f velocity) {
    mVelocity = velocity;
}

void Entity::setVelocity(float vx, float vy) {
    mVelocity.x = vx;
    mVelocity.y = vy;
}

sf::Vector2f Entity::getVelocity() const {
    return mVelocity;
}

void Entity::setPosition(float x, float y) {
    mSprite.setPosition(x, y);
}

void Entity::setPosition(sf::Vector2f position) {
    mSprite.setPosition(position);
}

sf::Vector2f Entity::getPosition() const {
    return mSprite.getPosition();
}

void Entity::update(sf::Time deltaTime) {
    mSprite.move(mVelocity * deltaTime.asSeconds());
}

void Entity::draw(sf::RenderWindow& window) const {
    window.draw(mSprite);
}
