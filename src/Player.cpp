#include "Player.h"

Player::Player() 
: mIsFocused(false)
, mLives(3)
, mSpells(2)
, mPower(1.0f)
, mIsSpellActive(false)
, mSpellTimer(sf::Time::Zero)
, mSpellDamageTimer(sf::Time::Zero)
, mInvincibleTimer(sf::Time::Zero)
{
    mShape.setSize(sf::Vector2f(20.f, 20.f));
    mShape.setFillColor(sf::Color::Red);
    mShape.setOutlineThickness(2.f);
    mShape.setOutlineColor(sf::Color(255, 200, 200)); // Light red outline
    mShape.setOrigin(10.f, 10.f);

    mHitbox.setRadius(3.f);
    mHitbox.setFillColor(sf::Color::White);
    mHitbox.setOrigin(3.f, 3.f);

    // Spell visual effect
    mSpellVisual.setRadius(40.f);
    mSpellVisual.setPointCount(6); // Hexagon
    mSpellVisual.setFillColor(sf::Color::Transparent);
    mSpellVisual.setOutlineColor(sf::Color(0, 255, 255, 200)); // Cyan
    mSpellVisual.setOutlineThickness(3.f);
    mSpellVisual.setOrigin(40.f, 40.f);
}

// update player position
void Player::update(sf::Time deltaTime) {
    sf::Vector2f offset = getVelocity() * deltaTime.asSeconds();
    mShape.move(offset);
    
    // Keep player inside game bounds
    sf::Vector2f pos = mShape.getPosition();
    if (pos.x < 10.f) pos.x = 10.f;
    if (pos.x > 1590.f) pos.x = 1590.f; // Updated for 1600 width
    if (pos.y < 10.f) pos.y = 10.f;
    if (pos.y > 1190.f) pos.y = 1190.f; // Updated for 1200 height
    mShape.setPosition(pos);
    mHitbox.setPosition(pos);

    Entity::setPosition(pos);

    // Update Spell
    if (mIsSpellActive) {
        mSpellTimer -= deltaTime;
        
        // Visual effect: Rotating Aura
        mSpellVisual.setPosition(pos);
        mSpellVisual.rotate(180.f * deltaTime.asSeconds()); // Rotate 180 deg/sec

        if (mSpellTimer <= sf::Time::Zero) {
            mIsSpellActive = false;
        }
    }

    // Update Invincibility
    if (mInvincibleTimer > sf::Time::Zero) {
        mInvincibleTimer -= deltaTime;
        // Flash effect
        int flashInterval = static_cast<int>(mInvincibleTimer.asMilliseconds() / 100);
        if (flashInterval % 2 == 0) {
            mShape.setFillColor(sf::Color(255, 0, 0, 100)); // Semi-transparent
        } else {
            mShape.setFillColor(sf::Color::Red);
        }
    } else {
        mShape.setFillColor(sf::Color::Red);
    }
}

// draw player
void Player::draw(sf::RenderWindow& window) const {
    if (mIsSpellActive) {
        window.draw(mSpellVisual);
    }
    window.draw(mShape);
    if (mIsFocused) {
        window.draw(mHitbox);
    }
}

bool Player::isFocused() const {
    return mIsFocused;
}

void Player::setFocused(bool focused) {
    mIsFocused = focused;
}

int Player::getLives() const {
    return mLives;
}

void Player::setLives(int lives) {
    mLives = lives;
}

int Player::getSpells() const {
    return mSpells;
}

void Player::setSpells(int spells) {
    mSpells = spells;
}

void Player::activateSpell() {
    if (mSpells > 0 && !mIsSpellActive) {
        mSpells--;
        mIsSpellActive = true;
        mSpellTimer = sf::seconds(5.f);
    }
}

void Player::setInvincible(sf::Time duration) {
    mInvincibleTimer = duration;
}

bool Player::isInvincible() const {
    return mInvincibleTimer > sf::Time::Zero;
}

bool Player::isSpellActive() const {
    return mIsSpellActive;
}

bool Player::trySpellDamageTick() {
    if (mIsSpellActive && mSpellDamageTimer >= sf::seconds(1.f)) {
        mSpellDamageTimer = sf::Time::Zero;
        return true;
    }
    return false;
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
    mIsSpellActive = false;
    mSpellTimer = sf::Time::Zero;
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
