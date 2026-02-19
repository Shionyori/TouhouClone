#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <memory>
#include <string>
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
    std::size_t fireFanPatternByTag(const std::string& tag, const sf::Vector2f& target, int count, float spreadDegrees, float speed, Bullet::Style style = Bullet::Style::EnemyOrb, int damage = 1, sf::Time lifetime = sf::Time::Zero);
    std::size_t fireAimedFanPatternByTag(const std::string& tag, int count, float spreadDegrees, float speed, Bullet::Style style = Bullet::Style::EnemyOrb, int damage = 1, sf::Time lifetime = sf::Time::Zero);
    std::size_t fireRingPatternByTag(const std::string& tag, int count, float speed, float baseAngleDegrees = 0.f, Bullet::Style style = Bullet::Style::EnemyOrb, int damage = 1, sf::Time lifetime = sf::Time::Zero);
    std::size_t fireEmitterBurstByTag(const std::string& tag, const Enemy::ShotEmitterConfig& config, float phaseAngleDegrees = 0.f);
    sf::Vector2f getPlayerPosition() const;

    std::size_t forceEnemiesRetreatByTag(const std::string& tag);
    std::size_t forceEnemiesAttackByTag(const std::string& tag);
    std::size_t addShotEmitterByTag(const std::string& tag, const Enemy::ShotEmitterConfig& config);
    std::size_t setShotEmitterEnabledByTag(const std::string& tag, const std::string& emitterName, bool enabled);
    std::size_t setAllShotEmittersEnabledByTag(const std::string& tag, bool enabled);
    std::size_t switchEnemiesPathByTag(const std::string& tag, const std::vector<sf::Vector2f>& waypoints, float speed, bool loop, sf::Time holdTime, bool easeInOut = false, bool useCurve = false, float curveTension = 0.f);
    std::size_t switchEnemiesPathProfileByTag(const std::string& tag, const std::vector<sf::Vector2f>& waypoints, const std::vector<float>& segmentSpeeds, const std::vector<float>& segmentHoldsSec, bool loop, bool easeInOut = false, bool useCurve = false, float curveTension = 0.f);

private:
    enum class StageTransitionPhase {
        None,
        FreeMove,
        FadeOut,
        FadeIn
    };

    void processEvents();
    void update(sf::Time deltaTime);
    void render();
    void handleInput();
    void spawnEnemies(sf::Time deltaTime);
    void checkCollisions();
    void updateStatistics(sf::Time deltaTime);
    void resetGame();
    void beginStageTransition();
    void advanceToNextStage();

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
    sf::Text mStageBannerText;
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
    bool mIsStageTransitioning;
    StageTransitionPhase mStageTransitionPhase;
    int mCurrentLevel;
    int mFinalLevel;
    int mStageTransitionTargetLevel;
    int mPlayerBulletDamage; // Variable for player bullet damage
    sf::Time mMissRecoveryTimer;
    sf::Time mGrazeChainTimer;
    sf::Time mGrazeFlashTimer;
    sf::Time mStageTransitionTimer;
    sf::Time mStageFreeMoveDuration;
    sf::Time mStageFadeDuration;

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
