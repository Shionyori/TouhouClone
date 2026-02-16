#include "Bullet.h"
#include <cmath>

Bullet::Bullet(sf::Vector2f position, sf::Vector2f velocity, bool isEnemy, int damage, Type type, Style style, sf::Time lifetime)
: mIsEnemy(isEnemy)
, mDamage(damage)
, mType(type)
, mStyle(style)
, mUsePolygonShape(false)
, mIsActive(true)
, mIsGrazed(false)
, mHitboxRadius(2.f) // Smaller hitbox radius
, mLifetime(lifetime)
, mAge(sf::Time::Zero)
{
    setPosition(position);
    setVelocity(velocity);

    if (mStyle == Style::Auto) {
        if (mIsEnemy) {
            mStyle = Style::EnemyOrb;
        } else if (mType == Type::Homing) {
            mStyle = Style::PlayerHoming;
        } else {
            mStyle = Style::PlayerMain;
        }
    }

    applyVisualStyle();
    syncShapePosition();
}

void Bullet::update(sf::Time deltaTime) {
    if (!mIsActive) return;

    mAge += deltaTime;
    if (mLifetime > sf::Time::Zero && mAge >= mLifetime) {
        mIsActive = false;
        return;
    }

    Entity::update(deltaTime);
    syncShapePosition();
}

void Bullet::draw(sf::RenderWindow& window) const {
    if (!mIsActive) return;
    if (mUsePolygonShape) {
        window.draw(mPolygonShape);
    } else {
        window.draw(mCircleShape);
    }
}

sf::FloatRect Bullet::getBounds() const {
    // Return a smaller bounding box for collision detection
    sf::Vector2f pos = getPosition();
    return sf::FloatRect(pos.x - mHitboxRadius, pos.y - mHitboxRadius, mHitboxRadius * 2.f, mHitboxRadius * 2.f);
}

void Bullet::setPosition(float x, float y) {
    Entity::setPosition(x, y);
    syncShapePosition();
}

void Bullet::setPosition(sf::Vector2f position) {
    Entity::setPosition(position);
    syncShapePosition();
}

void Bullet::applyVisualStyle() {
    mUsePolygonShape = false;
    mCircleShape = sf::CircleShape();
    mPolygonShape = sf::ConvexShape();

    if (mStyle == Style::PlayerMain) {
        mHitboxRadius = 2.f;
        mCircleShape.setRadius(5.f);
        mCircleShape.setPointCount(24);
        mCircleShape.setOrigin(5.f, 5.f);
        mCircleShape.setFillColor(sf::Color(255, 255, 150, 220));
        return;
    }

    if (mStyle == Style::PlayerHoming) {
        mHitboxRadius = 2.5f;
        mCircleShape.setRadius(5.5f);
        mCircleShape.setPointCount(20);
        mCircleShape.setOrigin(5.5f, 5.5f);
        mCircleShape.setFillColor(sf::Color(100, 255, 100, 200));
        mCircleShape.setOutlineThickness(1.5f);
        mCircleShape.setOutlineColor(sf::Color(220, 255, 220, 220));
        return;
    }

    if (mStyle == Style::EnemyOrb) {
        mHitboxRadius = 3.f;
        mCircleShape.setRadius(6.f);
        mCircleShape.setPointCount(24);
        mCircleShape.setOrigin(6.f, 6.f);
        mCircleShape.setFillColor(sf::Color(255, 80, 80, 220));
        mCircleShape.setOutlineThickness(2.f);
        mCircleShape.setOutlineColor(sf::Color(255, 210, 210, 220));
        return;
    }

    if (mStyle == Style::EnemyRing) {
        mHitboxRadius = 4.f;
        mCircleShape.setRadius(7.f);
        mCircleShape.setPointCount(28);
        mCircleShape.setOrigin(7.f, 7.f);
        mCircleShape.setFillColor(sf::Color::Transparent);
        mCircleShape.setOutlineThickness(2.4f);
        mCircleShape.setOutlineColor(sf::Color(255, 140, 140, 230));
        return;
    }

    mUsePolygonShape = true;
    mPolygonShape.setPointCount(4);

    if (mStyle == Style::EnemyNeedle) {
        mHitboxRadius = 3.2f;
        mPolygonShape.setPoint(0, sf::Vector2f(0.f, -9.f));
        mPolygonShape.setPoint(1, sf::Vector2f(3.f, 0.f));
        mPolygonShape.setPoint(2, sf::Vector2f(0.f, 9.f));
        mPolygonShape.setPoint(3, sf::Vector2f(-3.f, 0.f));
        mPolygonShape.setFillColor(sf::Color(255, 120, 80, 230));
        mPolygonShape.setOutlineThickness(1.5f);
        mPolygonShape.setOutlineColor(sf::Color(255, 220, 180, 220));
    } else {
        mHitboxRadius = 3.5f;
        mPolygonShape.setPoint(0, sf::Vector2f(0.f, -7.f));
        mPolygonShape.setPoint(1, sf::Vector2f(7.f, 0.f));
        mPolygonShape.setPoint(2, sf::Vector2f(0.f, 7.f));
        mPolygonShape.setPoint(3, sf::Vector2f(-7.f, 0.f));
        mPolygonShape.setFillColor(sf::Color(255, 70, 130, 220));
        mPolygonShape.setOutlineThickness(1.6f);
        mPolygonShape.setOutlineColor(sf::Color(255, 210, 230, 220));
    }

    mPolygonShape.setOrigin(0.f, 0.f);
}

void Bullet::syncShapePosition() {
    const sf::Vector2f position = getPosition();
    if (mUsePolygonShape) {
        mPolygonShape.setPosition(position);
        const sf::Vector2f velocity = getVelocity();
        const float speedSq = velocity.x * velocity.x + velocity.y * velocity.y;
        if (speedSq > 0.0001f) {
            float angleDeg = std::atan2(velocity.y, velocity.x) * 180.f / 3.14159265f;
            mPolygonShape.setRotation(angleDeg + 90.f);
        }
    } else {
        mCircleShape.setPosition(position);
    }
}

