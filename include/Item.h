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

    bool isActive() const;
    bool isAttracting() const;
    bool isCollecting() const;
    void startAttracting();
    void startCollecting();
    void deactivate();

private:
    Type mType;
    sf::RectangleShape mShape;
    bool mIsActive;
    bool mIsAttracting;
    bool mIsCollecting;
};
