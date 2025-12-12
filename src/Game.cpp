#include "Game.h"
#include <iostream>
#include <algorithm>

const float Game::PlayerSpeed = 300.f;
const sf::Time Game::TimePerFrame = sf::seconds(1.f / 60.f);
const float Game::GameWidth = 600.f;
const float Game::GameHeight = 600.f;
const float Game::UiWidth = 200.f;

Game::Game()
: mWindow(sf::VideoMode(800, 600), "Touhou Clone - C++ SFML")
, mPlayer(nullptr) 
, mFireTimer(sf::Time::Zero)
, mSpawnTimer(sf::Time::Zero)
, mScore(0)
, mIsGameOver(false)
{
    // 初始化玩家
    mPlayer = std::make_unique<Player>();
    mPlayer->setPosition(GameWidth / 2.f, GameHeight - 100.f);

    // Initialize Views
    mGameView.setSize(GameWidth, GameHeight);
    mGameView.setCenter(GameWidth / 2.f, GameHeight / 2.f);
    mGameView.setViewport(sf::FloatRect(0.f, 0.f, GameWidth / 800.f, 1.f));

    mUiView.setSize(UiWidth, GameHeight);
    mUiView.setCenter(UiWidth / 2.f, GameHeight / 2.f);
    mUiView.setViewport(sf::FloatRect(GameWidth / 800.f, 0.f, UiWidth / 800.f, 1.f));

    // Initialize UI Background
    mSidebarBackground.setSize(sf::Vector2f(UiWidth, GameHeight));
    mSidebarBackground.setFillColor(sf::Color(50, 50, 50));

    // Initialize Font (Using a default system font or loading one if available)
    // For this demo, we'll try to load arial.ttf, if not found, text won't show properly without a font
    // In a real project, you should bundle a font in assets/
    if (!mFont.loadFromFile("C:/Windows/Fonts/arial.ttf")) {
        // Handle error
        std::cerr << "Failed to load font" << std::endl;
    }

    // Initialize Text
    mScoreText.setFont(mFont);
    mScoreText.setCharacterSize(20);
    mScoreText.setFillColor(sf::Color::White);
    mScoreText.setPosition(10.f, 20.f);

    mLivesText.setFont(mFont);
    mLivesText.setCharacterSize(20);
    mLivesText.setFillColor(sf::Color::White);
    mLivesText.setPosition(10.f, 60.f);

    mBombsText.setFont(mFont);
    mBombsText.setCharacterSize(20);
    mBombsText.setFillColor(sf::Color::White);
    mBombsText.setPosition(10.f, 100.f);

    mGameOverText.setFont(mFont);
    mGameOverText.setCharacterSize(50);
    mGameOverText.setFillColor(sf::Color::Red);
    mGameOverText.setString("GAME OVER\nPress R to Restart");
    // Center text
    sf::FloatRect textRect = mGameOverText.getLocalBounds();
    mGameOverText.setOrigin(textRect.left + textRect.width / 2.0f,
                            textRect.top + textRect.height / 2.0f);
    mGameOverText.setPosition(GameWidth / 2.0f, GameHeight / 2.0f);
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
    if (mIsGameOver) {
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::R)) {
            resetGame();
        }
        return;
    }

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
        if (mFireTimer <= sf::Time::Zero) {
            // 发射子弹
            sf::Vector2f pos = mPlayer->getPosition();
            
            // Forward multi-column parallel shots
            // Center
            mBullets.push_back(Bullet(pos, sf::Vector2f(0.f, -800.f), false));
            // Left
            mBullets.push_back(Bullet(sf::Vector2f(pos.x - 15.f, pos.y + 10.f), sf::Vector2f(0.f, -800.f), false));
            // Right
            mBullets.push_back(Bullet(sf::Vector2f(pos.x + 15.f, pos.y + 10.f), sf::Vector2f(0.f, -800.f), false));
            
            mFireTimer = sf::seconds(0.1f); // 射速
        }
    }
}

void Game::update(sf::Time deltaTime) {
    if (mIsGameOver) return;

    mPlayer->update(deltaTime);

    // Keep player inside game bounds
    sf::Vector2f pos = mPlayer->getPosition();
    if (pos.x < 10.f) pos.x = 10.f;
    if (pos.x > GameWidth - 10.f) pos.x = GameWidth - 10.f;
    if (pos.y < 10.f) pos.y = 10.f;
    if (pos.y > GameHeight - 10.f) pos.y = GameHeight - 10.f;
    mPlayer->setPosition(pos);

    // 更新发射计时器
    mFireTimer -= deltaTime;
    
    // 更新子弹
    for (auto& bullet : mBullets) {
        bullet.update(deltaTime);
    }

    // 移除超出屏幕的子弹
    mBullets.erase(std::remove_if(mBullets.begin(), mBullets.end(),
        [](const Bullet& b) {
            sf::Vector2f pos = b.getPosition();
            return pos.y < -50.f || pos.y > GameHeight + 50.f || pos.x < -50.f || pos.x > GameWidth + 50.f;
        }), mBullets.end());

    // 生成敌人
    spawnEnemies(deltaTime);

    // 更新敌人
    for (auto& enemy : mEnemies) {
        enemy->update(deltaTime);
        enemy->tryShoot(deltaTime, mBullets, mPlayer->getPosition());
    }

    // 移除销毁的敌人
    mEnemies.erase(std::remove_if(mEnemies.begin(), mEnemies.end(),
        [](const std::unique_ptr<Enemy>& e) {
            return e->isDestroyed() || e->getPosition().y > GameHeight + 50.f;
        }), mEnemies.end());

    checkCollisions();
    updateStatistics(deltaTime);
}

void Game::updateStatistics(sf::Time deltaTime) {
    mScoreText.setString("Score: " + std::to_string(mScore));
    mLivesText.setString("Lives: " + std::to_string(mPlayer->getLives()));
    mBombsText.setString("Bombs: " + std::to_string(mPlayer->getBombs()));
}

void Game::render() {
    mWindow.clear(sf::Color::Black);

    // Draw Game Area
    mWindow.setView(mGameView);
    mPlayer->draw(mWindow);
    for (const auto& bullet : mBullets) {
        bullet.draw(mWindow);
    }
    for (const auto& enemy : mEnemies) {
        enemy->draw(mWindow);
    }

    if (mIsGameOver) {
        mWindow.draw(mGameOverText);
    }

    // Draw UI Area
    mWindow.setView(mUiView);
    mWindow.draw(mSidebarBackground);
    mWindow.draw(mScoreText);
    mWindow.draw(mLivesText);
    mWindow.draw(mBombsText);

    mWindow.display();
}

void Game::spawnEnemies(sf::Time deltaTime) {
    mSpawnTimer += deltaTime;
    if (mSpawnTimer > sf::seconds(1.f)) {
        mSpawnTimer = sf::Time::Zero;
        
        // Random X position
        float x = static_cast<float>(rand() % static_cast<int>(GameWidth - 40) + 20);
        
        // Random type
        int type = rand() % 3;
        mEnemies.push_back(std::make_unique<Enemy>(static_cast<Enemy::Type>(type), x, -50.f));
    }
}

void Game::checkCollisions() {
    // Player collision with Enemies
    sf::FloatRect playerHitbox = mPlayer->getHitboxBounds();

    for (auto& enemy : mEnemies) {
        if (enemy->isDestroyed()) continue;
        
        sf::FloatRect enemyBounds = enemy->getBounds();

        // Check collision between Player and Enemy
        if (playerHitbox.intersects(enemyBounds)) {
            enemy->takeDamage(100); // Destroy enemy
            
            // Player takes damage
            int lives = mPlayer->getLives();
            if (lives > 0) {
                mPlayer->setLives(lives - 1);
                mPlayer->reset(GameWidth / 2.f, GameHeight - 100.f);
                // Clear bullets to give player a chance
                mBullets.clear();
                return;
            } else {
                mIsGameOver = true;
            }
        }
        
        // Check collision with bullets (Player Bullets vs Enemy)
        for (auto& bullet : mBullets) {
            if (bullet.isEnemyBullet()) continue;
            if (bullet.getPosition().y < -50.f) continue; // Skip dead bullets

            if (enemyBounds.intersects(bullet.getBounds())) {
                enemy->takeDamage(1);
                // Move bullet off screen to remove it
                bullet.setPosition(-1000.f, -1000.f); 
                
                if (enemy->isDestroyed()) {
                    mScore += 100;
                }
            }
        }
    }

    // Check collision between Player and Enemy Bullets
    for (auto& bullet : mBullets) {
        if (!bullet.isEnemyBullet()) continue;
        
        // Skip if bullet is already "removed" (off screen)
        if (bullet.getPosition().x < -50.f) continue;

        if (playerHitbox.intersects(bullet.getBounds())) {
            // Player takes damage
            int lives = mPlayer->getLives();
            if (lives > 0) {
                mPlayer->setLives(lives - 1);
                mPlayer->reset(GameWidth / 2.f, GameHeight - 100.f);
                mBullets.clear();
                return;
            } else {
                mIsGameOver = true;
            }
        }
    }
}

void Game::resetGame() {
    mIsGameOver = false;
    mScore = 0;
    mPlayer->setLives(3);
    mPlayer->setBombs(2);
    mPlayer->reset(GameWidth / 2.f, GameHeight - 100.f);
    mEnemies.clear();
    mBullets.clear();
    mSpawnTimer = sf::Time::Zero;
    mFireTimer = sf::Time::Zero;
}
