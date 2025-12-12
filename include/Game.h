#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <memory>
#include "Player.h"
#include "Bullet.h"

class Game {
public:
    Game();
    void run();

private:
    void processEvents();
    void update(sf::Time deltaTime);
    void render();
    void handleInput();

    sf::RenderWindow mWindow;
    std::unique_ptr<Player> mPlayer;
    std::vector<Bullet> mBullets;
    
    // 简单的生成子弹计时器
    sf::Time mFireTimer;
    
    static const float PlayerSpeed;
    static const sf::Time TimePerFrame;
};
