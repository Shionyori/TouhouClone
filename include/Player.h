#pragma once
#include "Entity.h"

class Player : public Entity {
public:
    Player();
    virtual void draw(sf::RenderWindow& window) const override;
    virtual void update(sf::Time deltaTime) override;

    void setFocused(bool focused);
    bool isFocused() const;

    int getLives() const;
    void setLives(int lives);
    int getSpells() const;
    void setSpells(int spells);

    void activateSpell();
    bool isSpellActive() const;
    bool trySpellDamageTick(); // Returns true if damage should be dealt this frame

    void setInvincible(sf::Time duration);
    bool isInvincible() const;

    float getPower() const;
    void setPower(float power);
    void increasePower(float amount);

    sf::FloatRect getHitboxBounds() const;
    sf::FloatRect getBounds() const;
    void reset(float x, float y);

    // Hiding Entity::setPosition to update local shapes
    void setPosition(float x, float y);
    void setPosition(sf::Vector2f position);

private:
    sf::RectangleShape mShape;
    sf::CircleShape mHitbox;
    bool mIsFocused;
    int mLives;
    int mSpells;
    float mPower;

    // Spell related
    bool mIsSpellActive;
    sf::Time mSpellTimer;
    sf::Time mSpellDamageTimer;
    sf::CircleShape mSpellVisual;
    
    sf::Time mInvincibleTimer;
};
