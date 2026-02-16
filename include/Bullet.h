#pragma once
#include "Entity.h"

class Bullet : public Entity {
public:
    enum class Type {
        Straight,
        Homing
    };

    enum class Style {
        Auto,
        PlayerMain,
        PlayerHoming,
        EnemyOrb,
        EnemyNeedle,
        EnemyDiamond,
        EnemyRing
    };

    Bullet(sf::Vector2f position, sf::Vector2f velocity, bool isEnemy = false, int damage = 1, Type type = Type::Straight, Style style = Style::Auto, sf::Time lifetime = sf::Time::Zero);
    virtual void draw(sf::RenderWindow& window) const override;
    virtual void update(sf::Time deltaTime) override;
    
    // Override setPosition to update the shape
    void setPosition(float x, float y);
    void setPosition(sf::Vector2f position);

    sf::FloatRect getBounds() const;
    bool isEnemyBullet() const { return mIsEnemy; }
    int getDamage() const { return mDamage; }
    Type getType() const { return mType; }
    Style getStyle() const { return mStyle; }
    
    bool isActive() const { return mIsActive; }
    void destroy() { mIsActive = false; }

    bool isGrazed() const { return mIsGrazed; }
    void graze() { mIsGrazed = true; }

private:
    sf::CircleShape mCircleShape;
    sf::ConvexShape mPolygonShape;
    bool mUsePolygonShape;
    float mHitboxRadius;
    bool mIsEnemy;
    int mDamage;
    bool mIsActive;
    bool mIsGrazed;
    Type mType;
    Style mStyle;
    sf::Time mLifetime;
    sf::Time mAge;

    void applyVisualStyle();
    void syncShapePosition();
};
