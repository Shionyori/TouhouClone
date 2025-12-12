#include "Game.h"
#include <iostream>
#include <algorithm>

const float Game::PlayerSpeed = 300.f;
const sf::Time Game::TimePerFrame = sf::seconds(1.f / 60.f);

Game::Game()
: mWindow(sf::VideoMode(800, 600), "Touhou Clone - C++ SFML")
, mPlayer(nullptr) 
, mFireTimer(sf::Time::Zero)
{
    // 初始化玩家
    mPlayer = std::make_unique<Player>();
    mPlayer->setPosition(400.f, 500.f);
}

void Game::run() {
    sf::Clock clock;
    sf::Time timeSinceLastUpdate = sf::Time::Zero;

    while (mWindow.isOpen()) {
        sf::Time elapsedTime = clock.restart();
        timeSinceLastUpdate += elapsedTime;

        while (timeSinceLastUpdate > TimePerFrame) {
            timeSinceLastUpdate -= TimePerFrame;
            processEvents();
            update(TimePerFrame);
        }

        render();
    }
}

void Game::processEvents() {
    sf::Event event;
    while (mWindow.pollEvent(event)) {
        if (event.type == sf::Event::Closed)
            mWindow.close();
    }
    handleInput();
}

void Game::handleInput() {
    sf::Vector2f movement(0.f, 0.f);
    
    bool isFocused = sf::Keyboard::isKeyPressed(sf::Keyboard::LShift) || sf::Keyboard::isKeyPressed(sf::Keyboard::RShift);
    mPlayer->setFocused(isFocused);
    
    float currentSpeed = isFocused ? PlayerSpeed / 2.f : PlayerSpeed;

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Up))
        movement.y -= currentSpeed;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Down))
        movement.y += currentSpeed;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Left))
        movement.x -= currentSpeed;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Right))
        movement.x += currentSpeed;

    mPlayer->setVelocity(movement);

    // 发射子弹
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Z)) {
        // 简单的发射逻辑，实际应该在Player类中处理或有冷却时间
        // 这里为了演示简化处理，我们在update里处理冷却
    }
}

void Game::update(sf::Time deltaTime) {
    mPlayer->update(deltaTime);

    // 简单的射击冷却逻辑
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Z)) {
        if (mFireTimer <= sf::Time::Zero) {
            // 发射子弹
            sf::Vector2f pos = mPlayer->getPosition();
            // 创建一个向上的子弹
            mBullets.push_back(Bullet(pos, sf::Vector2f(0.f, -800.f)));
            mFireTimer = sf::seconds(0.1f); // 射速
        }
    }
    mFireTimer -= deltaTime;

    // 更新子弹
    for (auto& bullet : mBullets) {
        bullet.update(deltaTime);
    }

    // 移除超出屏幕的子弹
    mBullets.erase(std::remove_if(mBullets.begin(), mBullets.end(),
        [](const Bullet& b) {
            return b.getPosition().y < -50.f; // 简单的边界检查
        }), mBullets.end());
}

void Game::render() {
    mWindow.clear();
    mPlayer->draw(mWindow);
    for (const auto& bullet : mBullets) {
        bullet.draw(mWindow);
    }
    mWindow.display();
}
