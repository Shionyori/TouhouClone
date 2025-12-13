#pragma once
#include "Entity.h"

class Item : public Entity {
public:
    enum Type {
        Power,
        Score,
        Spell,
        Health
    };

    Item(Type type, float x, float y);
    
    virtual void update(sf::Time deltaTime) override;
    virtual void draw(sf::RenderWindow& window) const override;
    sf::FloatRect getBounds() const;
    Type getType() const;

private:
    Type mType;
    sf::RectangleShape mShape;
};
