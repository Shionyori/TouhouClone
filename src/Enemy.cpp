#include "Enemy.h"
#include <cmath>

Enemy::Enemy(Type type, float x, float y)
: mType(type)
, mHitpoints(1)
, mFireTimer(sf::Time::Zero)
{
    setPosition(x, y);
    
    mShape.setSize(sf::Vector2f(20.f, 20.f));
    mShape.setOrigin(10.f, 10.f);
    mShape.setPosition(x, y);

    if (type == Basic) {
        mHitpoints = 1;
        setVelocity(0.f, 100.f);
        mShape.setFillColor(sf::Color::Blue);
    } else if (type == Fast) {
        mHitpoints = 1;
        setVelocity(0.f, 200.f);
        mShape.setFillColor(sf::Color::Cyan);
    } else if (type == Tank) {
        mHitpoints = 5;
        setVelocity(0.f, 50.f);
        mShape.setFillColor(sf::Color::Magenta);
        mShape.setSize(sf::Vector2f(40.f, 40.f));
        mShape.setOrigin(20.f, 20.f);
    }
}

void Enemy::update(sf::Time deltaTime) {
    Entity::update(deltaTime);
    mShape.setPosition(getPosition());
}

void Enemy::draw(sf::RenderWindow& window) const {
    window.draw(mShape);
}

bool Enemy::isDestroyed() const {
    return mHitpoints <= 0;
}

void Enemy::takeDamage(int damage) {
    mHitpoints -= damage;
}

sf::FloatRect Enemy::getBounds() const {
    return mShape.getGlobalBounds();
}

void Enemy::tryShoot(sf::Time deltaTime, std::vector<Bullet>& bullets, sf::Vector2f playerPos) {
    mFireTimer += deltaTime;

    sf::Time fireInterval;
    if (mType == Basic) fireInterval = sf::seconds(1.5f);
    else if (mType == Fast) fireInterval = sf::seconds(1.0f);
    else if (mType == Tank) fireInterval = sf::seconds(2.0f);

    if (mFireTimer >= fireInterval) {
        mFireTimer = sf::Time::Zero;
        sf::Vector2f pos = getPosition();

        if (mType == Basic) {
            // Shoot straight down
            bullets.push_back(Bullet(pos, sf::Vector2f(0.f, 200.f), true));
        }
        else if (mType == Fast) {
            // Aim at player
            float dx = playerPos.x - pos.x;
            float dy = playerPos.y - pos.y;
            float angle = std::atan2(dy, dx);
            float speed = 300.f;
            bullets.push_back(Bullet(pos, sf::Vector2f(std::cos(angle) * speed, std::sin(angle) * speed), true));
        }
        else if (mType == Tank) {
            // 3-way spread
            float speed = 150.f;
            // Center
            bullets.push_back(Bullet(pos, sf::Vector2f(0.f, speed), true));
            // Left diagonal (approx 30 degrees)
            bullets.push_back(Bullet(pos, sf::Vector2f(-speed * 0.5f, speed * 0.866f), true));
            // Right diagonal
            bullets.push_back(Bullet(pos, sf::Vector2f(speed * 0.5f, speed * 0.866f), true));
        }
    }
}
