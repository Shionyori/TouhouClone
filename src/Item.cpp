#include "Item.h"

Item::Item(Type type, float x, float y)
: mType(type)
{
    setPosition(x, y);
    
    if (type == Spell || type == Health) {
        mShape.setSize(sf::Vector2f(16.f, 16.f));
        mShape.setOrigin(8.f, 8.f);
    } else {
        mShape.setSize(sf::Vector2f(10.f, 10.f));
        mShape.setOrigin(5.f, 5.f);
    }
    mShape.setPosition(x, y);

    if (type == Power) {
        mShape.setFillColor(sf::Color::Red); // P points are usually red squares in Touhou
    } else if (type == Score) {
        mShape.setFillColor(sf::Color::Blue); // Score items as blue squares
    } else if (type == Spell) {
        mShape.setFillColor(sf::Color::Green); // Spell items as green squares
    } else if (type == Health) {
        mShape.setFillColor(sf::Color::Magenta); // Health items as magenta squares
    }

    // Items fall down slowly
    setVelocity(0.f, 150.f);
}

void Item::update(sf::Time deltaTime) {
    Entity::update(deltaTime);
    mShape.setPosition(getPosition());
}

void Item::draw(sf::RenderWindow& window) const {
    window.draw(mShape);
}

sf::FloatRect Item::getBounds() const {
    return mShape.getGlobalBounds();
}

Item::Type Item::getType() const {
    return mType;
}
