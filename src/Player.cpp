#include "Player.h"

Player::Player() 
: mIsFocused(false)
{
    mShape.setSize(sf::Vector2f(20.f, 20.f));
    mShape.setFillColor(sf::Color::Red);
    mShape.setOrigin(10.f, 10.f);

    mHitbox.setRadius(3.f);
    mHitbox.setFillColor(sf::Color::White);
    mHitbox.setOrigin(3.f, 3.f);
}

void Player::update(sf::Time deltaTime) {
    sf::Vector2f offset = getVelocity() * deltaTime.asSeconds();
    mShape.move(offset);
    
    // Keep player inside window bounds (simple check)
    sf::Vector2f pos = mShape.getPosition();
    if (pos.x < 10.f) pos.x = 10.f;
    if (pos.x > 790.f) pos.x = 790.f;
    if (pos.y < 10.f) pos.y = 10.f;
    if (pos.y > 590.f) pos.y = 590.f;
    mShape.setPosition(pos);
    mHitbox.setPosition(pos);

    Entity::setPosition(pos);
}

void Player::draw(sf::RenderWindow& window) const {
    window.draw(mShape);
    if (mIsFocused) {
        window.draw(mHitbox);
    }
}

void Player::setFocused(bool focused) {
    mIsFocused = focused;
}

bool Player::isFocused() const {
    return mIsFocused;
}
