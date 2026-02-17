#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <memory>
#include "Player.h"
#include "Bullet.h"
#include "Enemy.h"
#include "Item.h"
#include "Spell.h"

class Boss; // Forward declaration
class LevelManager; // Forward declaration

class Game {
public:
    Game();
    ~Game();
    void run();
    
    // Methods for LevelManager to control the game
    Enemy* spawnEnemy(Enemy::Type type, float x, float y);
    void spawnBoss(std::unique_ptr<Boss> boss);
    void spawnEnemyBullet(const sf::Vector2f& position, const sf::Vector2f& velocity, Bullet::Style style = Bullet::Style::EnemyOrb, int damage = 1, sf::Time lifetime = sf::Time::Zero);
    void fireFanPattern(const sf::Vector2f& origin, const sf::Vector2f& target, int count, float spreadDegrees, float speed, Bullet::Style style = Bullet::Style::EnemyOrb, int damage = 1, sf::Time lifetime = sf::Time::Zero);
    void fireRingPattern(const sf::Vector2f& origin, int count, float speed, float baseAngleDegrees = 0.f, Bullet::Style style = Bullet::Style::EnemyOrb, int damage = 1, sf::Time lifetime = sf::Time::Zero);
    sf::Vector2f getPlayerPosition() const;

private:
    void processEvents();
    void update(sf::Time deltaTime);
    void render();
    void handleInput();
    void spawnEnemies(sf::Time deltaTime);
    void checkCollisions();
    void updateStatistics(sf::Time deltaTime);
    void resetGame();

    sf::RenderWindow mWindow;
    std::unique_ptr<Player> mPlayer;
    std::unique_ptr<LevelManager> mLevelManager; // Add LevelManager
    std::vector<Bullet> mBullets;
    std::vector<std::unique_ptr<Enemy>> mEnemies;
    Boss* mActiveBoss; // Pointer to the active boss (if any) for UI
    std::vector<std::unique_ptr<Item>> mItems;
    std::vector<std::unique_ptr<Spell>> mSpells;
    
    // UI Elements
    sf::Font mFont;
    sf::Text mHiScoreText;
    sf::Text mScoreText;
    sf::Text mLivesText;
    sf::Text mBombsText;
    sf::Text mPowerText;
    sf::Text mGrazeText;
    sf::Text mTimeText;
    sf::Text mGameOverText;
    sf::RectangleShape mSidebarBackground;
    sf::View mGameView;
    sf::View mUiView;

    // Game State
    int mHiScore;
    int mScore;
    int mGrazeCount;
    int mGrazeChain;
    int mBestGrazeChain;
    sf::Time mLevelTime;
    bool mIsGameOver;
    int mPlayerBulletDamage; // Variable for player bullet damage
    sf::Time mMissRecoveryTimer;
    sf::Time mGrazeChainTimer;
    sf::Time mGrazeFlashTimer;

    // 简单的生成子弹计时器
    sf::Time mFireTimer;
    sf::Time mHomingFireTimer;
    sf::Time mSpawnTimer;
    
    static const float PlayerSpeed;
    static const sf::Time TimePerFrame;
    
    // Constants for layout
    static const float GameWidth;
    static const float GameHeight;
    static const float UiWidth;
};
