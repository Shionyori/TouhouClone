#include "Player.h"

Player::Player() 
: mIsFocused(false)
, mLives(3)
, mBombs(2)
, mPower(1.0f)
{
    mShape.setSize(sf::Vector2f(20.f, 20.f));
    mShape.setFillColor(sf::Color::Red);
    mShape.setOrigin(10.f, 10.f);

    mHitbox.setRadius(3.f);
    mHitbox.setFillColor(sf::Color::White);
    mHitbox.setOrigin(3.f, 3.f);
}

// 更新玩家位置
void Player::update(sf::Time deltaTime) {
    sf::Vector2f offset = getVelocity() * deltaTime.asSeconds();
    mShape.move(offset);
    
    // 限制玩家在窗口内移动
    sf::Vector2f pos = mShape.getPosition();
    if (pos.x < 10.f) pos.x = 10.f;
    if (pos.x > 790.f) pos.x = 790.f;
    if (pos.y < 10.f) pos.y = 10.f;
    if (pos.y > 590.f) pos.y = 590.f;
    mShape.setPosition(pos);
    mHitbox.setPosition(pos);

    Entity::setPosition(pos);
}

// 绘制玩家
void Player::draw(sf::RenderWindow& window) const {
    window.draw(mShape);
    if (mIsFocused) {
        window.draw(mHitbox);
    }
}

// 聚焦状态
void Player::setFocused(bool focused) {
    mIsFocused = focused;
}

bool Player::isFocused() const {
    return mIsFocused;
}

int Player::getLives() const {
    return mLives;
}

void Player::setLives(int lives) {
    mLives = lives;
}

int Player::getBombs() const {
    return mBombs;
}

void Player::setBombs(int bombs) {
    mBombs = bombs;
}

float Player::getPower() const {
    return mPower;
}

void Player::setPower(float power) {
    mPower = power;
    if (mPower > 5.0f) mPower = 5.0f;
    if (mPower < 1.0f) mPower = 1.0f;
}

void Player::increasePower(float amount) {
    mPower += amount;
    if (mPower > 5.0f) mPower = 5.0f;
}

sf::FloatRect Player::getHitboxBounds() const {
    return mHitbox.getGlobalBounds();
}

sf::FloatRect Player::getBounds() const {
    return mShape.getGlobalBounds();
}

void Player::reset(float x, float y) {
    setPosition(x, y);
    // Reset other states if needed
}

void Player::setPosition(float x, float y) {
    Entity::setPosition(x, y);
    mShape.setPosition(x, y);
    mHitbox.setPosition(x, y);
}

void Player::setPosition(sf::Vector2f position) {
    Entity::setPosition(position);
    mShape.setPosition(position);
    mHitbox.setPosition(position);
}
