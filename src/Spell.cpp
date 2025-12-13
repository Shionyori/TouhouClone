#include "Spell.h"

Spell::Spell(float x, float y)
: mGrowthRate(50.f) // Grows by 50 pixels per second
, mLifetime(sf::seconds(5.f))
, mAliveTime(sf::Time::Zero)
{
    setPosition(x, y);
    setVelocity(0.f, -100.f); // Slow forward speed

    mShape.setRadius(20.f);
    mShape.setPointCount(30); // Smooth circle
    mShape.setFillColor(sf::Color(100, 100, 255, 150)); // Semi-transparent blue
    mShape.setOutlineColor(sf::Color::White);
    mShape.setOutlineThickness(2.f);
    mShape.setOrigin(20.f, 20.f);
    mShape.setPosition(x, y);
}

void Spell::update(sf::Time deltaTime) {
    Entity::update(deltaTime);
    mAliveTime += deltaTime;

    // Grow
    float currentRadius = mShape.getRadius();
    float newRadius = currentRadius + mGrowthRate * deltaTime.asSeconds();
    mShape.setRadius(newRadius);
    mShape.setOrigin(newRadius, newRadius); // Keep centered

    // Update position
    mShape.setPosition(getPosition());
    
    // Rotate slightly for visual effect
    mShape.rotate(90.f * deltaTime.asSeconds());
}

void Spell::draw(sf::RenderWindow& window) const {
    window.draw(mShape);
}

sf::FloatRect Spell::getBounds() const {
    return mShape.getGlobalBounds();
}

bool Spell::isFinished() const {
    return mAliveTime >= mLifetime;
}
