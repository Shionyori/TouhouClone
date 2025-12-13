#include "Item.h"

Item::Item(Type type, float x, float y)
: mType(type)
{
    setPosition(x, y);
    
    mShape.setSize(sf::Vector2f(10.f, 10.f));
    mShape.setOrigin(5.f, 5.f);
    mShape.setPosition(x, y);

    if (type == Power) {
        mShape.setFillColor(sf::Color::Red); // P points are usually red squares in Touhou
    } else if (type == Score) {
        mShape.setFillColor(sf::Color::Green); // Score items as green squares
    } else if (type == Spell) {
        mShape.setFillColor(sf::Color::Blue); // Spell items as blue
    } else if (type == Health) {
        mShape.setFillColor(sf::Color::Magenta); // Health items as magenta
    }

    // Items fall down slowly
    setVelocity(0.f, 100.f);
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
