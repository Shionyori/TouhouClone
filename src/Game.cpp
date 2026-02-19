#include "Game.h"
#include "LevelManager.h"
#include "Boss.h"
#include <iostream>
#include <algorithm>
#include <cmath>
#include <string>

const float Game::PlayerSpeed = 300.f;
const sf::Time Game::TimePerFrame = sf::seconds(1.f / 60.f);
const float Game::GameWidth = 600.f;
const float Game::GameHeight = 800.f;
const float Game::UiWidth = 300.f;

Game::Game()
: mWindow(sf::VideoMode(static_cast<int>((GameWidth + UiWidth) * 1.5f), static_cast<int>(GameHeight * 1.5f)), "Touhou Clone - C++ SFML")
, mPlayer(nullptr) 
, mFireTimer(sf::Time::Zero)
, mHomingFireTimer(sf::Time::Zero)
, mSpawnTimer(sf::Time::Zero)
, mScore(0)
, mHiScore(0)
, mGrazeCount(0)
, mGrazeChain(0)
, mBestGrazeChain(0)
, mLevelTime(sf::Time::Zero)
, mIsGameOver(false)
, mIsStageTransitioning(false)
, mStageTransitionPhase(StageTransitionPhase::None)
, mCurrentLevel(1)
, mFinalLevel(2)
, mStageTransitionTargetLevel(1)
, mPlayerBulletDamage(1) // Default damage
, mMissRecoveryTimer(sf::Time::Zero)
, mGrazeChainTimer(sf::Time::Zero)
, mGrazeFlashTimer(sf::Time::Zero)
, mStageTransitionTimer(sf::Time::Zero)
, mStageFreeMoveDuration(sf::seconds(2.8f))
, mStageFadeDuration(sf::seconds(1.8f))
, mActiveBoss(nullptr)
{
    // Initialize Level Manager
    mLevelManager = std::make_unique<LevelManager>(*this);
    mLevelManager->loadLevel(mCurrentLevel);

    // Initialize Player
    mPlayer = std::make_unique<Player>();
    mPlayer->setPosition(GameWidth / 2.f, GameHeight - 100.f);

    // Initialize Views
    float totalWidth = GameWidth + UiWidth;

    mGameView.setSize(GameWidth, GameHeight);
    mGameView.setCenter(GameWidth / 2.f, GameHeight / 2.f);
    mGameView.setViewport(sf::FloatRect(0.f, 0.f, GameWidth / totalWidth, 1.f));

    mUiView.setSize(UiWidth, GameHeight);
    mUiView.setCenter(UiWidth / 2.f, GameHeight / 2.f);
    mUiView.setViewport(sf::FloatRect(GameWidth / totalWidth, 0.f, UiWidth / totalWidth, 1.f));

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
    mHiScoreText.setFont(mFont);
    mHiScoreText.setCharacterSize(20);
    mHiScoreText.setFillColor(sf::Color::White);
    mHiScoreText.setPosition(10.f, 20.f);

    mScoreText.setFont(mFont);
    mScoreText.setCharacterSize(20);
    mScoreText.setFillColor(sf::Color::White);
    mScoreText.setPosition(10.f, 60.f);

    mLivesText.setFont(mFont);
    mLivesText.setCharacterSize(20);
    mLivesText.setFillColor(sf::Color::Magenta);
    mLivesText.setPosition(10.f, 100.f);

    mBombsText.setFont(mFont);
    mBombsText.setCharacterSize(20);
    mBombsText.setFillColor(sf::Color::Green);
    mBombsText.setPosition(10.f, 140.f);

    mPowerText.setFont(mFont);
    mPowerText.setCharacterSize(20);
    mPowerText.setFillColor(sf::Color::Red);
    mPowerText.setPosition(10.f, 180.f);

    mGrazeText.setFont(mFont);
    mGrazeText.setCharacterSize(20);
    mGrazeText.setFillColor(sf::Color::White);
    mGrazeText.setPosition(10.f, 220.f);

    mTimeText.setFont(mFont);
    mTimeText.setCharacterSize(20);
    mTimeText.setFillColor(sf::Color::White);
    mTimeText.setPosition(10.f, 260.f);

    mGameOverText.setFont(mFont);
    mGameOverText.setCharacterSize(50);
    mGameOverText.setFillColor(sf::Color::White);
    mGameOverText.setString("GAME OVER\nPress R to Restart");
    // Center text
    sf::FloatRect textRect = mGameOverText.getLocalBounds();
    mGameOverText.setOrigin(textRect.left + textRect.width / 2.0f,
                            textRect.top + textRect.height / 2.0f);
    mGameOverText.setPosition(GameWidth / 2.0f, GameHeight / 2.0f);

    mStageBannerText.setFont(mFont);
    mStageBannerText.setCharacterSize(48);
    mStageBannerText.setFillColor(sf::Color::White);
    mStageBannerText.setOutlineColor(sf::Color::Black);
    mStageBannerText.setOutlineThickness(2.f);
    mStageBannerText.setString("");

    // Initial stage title intro (Stage 1)
    mIsStageTransitioning = true;
    mStageTransitionPhase = StageTransitionPhase::FadeIn;
    mStageTransitionTimer = mStageFadeDuration + sf::seconds(0.6f);
    mStageTransitionTargetLevel = mCurrentLevel;
    mStageBannerText.setString("STAGE " + std::to_string(mCurrentLevel));
}

Game::~Game() = default;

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
        movement.y -= 1.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Down))
        movement.y += 1.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Left))
        movement.x -= 1.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Right))
        movement.x += 1.f;

    // Normalize vector to maintain consistent speed diagonally
    if (movement.x != 0.f || movement.y != 0.f) {
        float length = std::sqrt(movement.x * movement.x + movement.y * movement.y);
        movement /= length;
        movement *= currentSpeed;
    }

    mPlayer->setVelocity(movement);

    // Spell
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::X)) {
        if (mPlayer->getSpells() > 0 && !mPlayer->isSpellActive()) {
            mPlayer->activateSpell();
            mSpells.push_back(std::make_unique<Spell>(mPlayer->getPosition().x, mPlayer->getPosition().y));
        }
    }

    // player shooting
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Z) && !mPlayer->isSpellActive()) {
        sf::Vector2f pos = mPlayer->getPosition();
        float power = mPlayer->getPower();
        
        int baseDamage = mPlayerBulletDamage;
        if (power >= 5.0f) {
            baseDamage += 1; // Level 5 damage up
        }

        // Straight Bullets (Main Gun) - Always 2 streams
        if (mFireTimer <= sf::Time::Zero) {
            float offsetX = isFocused ? 8.f : 12.f;
            mBullets.push_back(Bullet(sf::Vector2f(pos.x - offsetX, pos.y), sf::Vector2f(0.f, -900.f), false, baseDamage, Bullet::Type::Straight));
            mBullets.push_back(Bullet(sf::Vector2f(pos.x + offsetX, pos.y), sf::Vector2f(0.f, -900.f), false, baseDamage, Bullet::Type::Straight));
            
            mFireTimer = sf::seconds(0.08f);
        }

        // Homing Bullets
        if (mHomingFireTimer <= sf::Time::Zero) {
            int homingCount = 0;
            // Level 1 (1.0-1.99): 1 homing
            // Level 2 (2.0-2.99): 2 homing
            // Level 3 (3.0-3.99): 3 homing
            // Level 4+ (4.0+): 4 homing
            
            if (power >= 1.0f && power < 2.0f) homingCount = 1;
            else if (power >= 2.0f && power < 3.0f) homingCount = 2;
            else if (power >= 3.0f && power < 4.0f) homingCount = 3;
            else if (power >= 4.0f) homingCount = 4;

            if (homingCount > 0) {
                int homingDamage = baseDamage; 
                float speed = 600.f;
                float homingInterval = 0.2f;

                // Define positions based on count and focus mode
                std::vector<sf::Vector2f> offsets;
                
                if (isFocused) {
                    // Concentrated positions (Forward focused)
                    if (homingCount == 1) {
                        offsets.push_back(sf::Vector2f(0.f, -15.f));
                    } else if (homingCount == 2) {
                        offsets.push_back(sf::Vector2f(-12.f, -10.f));
                        offsets.push_back(sf::Vector2f(12.f, -10.f));
                    } else if (homingCount == 3) {
                        offsets.push_back(sf::Vector2f(-18.f, -5.f));
                        offsets.push_back(sf::Vector2f(0.f, -20.f));
                        offsets.push_back(sf::Vector2f(18.f, -5.f));
                    } else if (homingCount == 4) {
                        offsets.push_back(sf::Vector2f(-24.f, 0.f));
                        offsets.push_back(sf::Vector2f(-10.f, -15.f));
                        offsets.push_back(sf::Vector2f(10.f, -15.f));
                        offsets.push_back(sf::Vector2f(24.f, 0.f));
                    }
                } else {
                    // Dispersed positions (Wider spread)
                    if (homingCount == 1) {
                        offsets.push_back(sf::Vector2f(0.f, -20.f));
                    } else if (homingCount == 2) {
                        offsets.push_back(sf::Vector2f(-35.f, 0.f));
                        offsets.push_back(sf::Vector2f(35.f, 0.f));
                    } else if (homingCount == 3) {
                        offsets.push_back(sf::Vector2f(-45.f, 10.f));
                        offsets.push_back(sf::Vector2f(0.f, -30.f));
                        offsets.push_back(sf::Vector2f(45.f, 10.f));
                    } else if (homingCount == 4) {
                        offsets.push_back(sf::Vector2f(-60.f, 20.f));
                        offsets.push_back(sf::Vector2f(-25.f, -10.f));
                        offsets.push_back(sf::Vector2f(25.f, -10.f));
                        offsets.push_back(sf::Vector2f(60.f, 20.f));
                    }
                }

                for (const auto& offset : offsets) {
                    // Initial velocity with slight spread based on offset x
                    float spreadX = isFocused ? offset.x * 1.0f : offset.x * 3.0f; 
                    mBullets.push_back(Bullet(pos + offset, sf::Vector2f(spreadX, -speed), false, homingDamage, Bullet::Type::Homing));
                }
                
                mHomingFireTimer = sf::seconds(homingInterval);
            }
        }
    }
}

void Game::update(sf::Time deltaTime) {
    if (mIsGameOver) return;

    if (mIsStageTransitioning) {
        mStageTransitionTimer -= deltaTime;
        if (mStageTransitionTimer <= sf::Time::Zero) {
            if (mStageTransitionPhase == StageTransitionPhase::FreeMove) {
                mStageTransitionPhase = StageTransitionPhase::FadeOut;
                mStageTransitionTimer = mStageFadeDuration;
            } else if (mStageTransitionPhase == StageTransitionPhase::FadeOut) {
                if (mStageTransitionTargetLevel > mCurrentLevel && mStageTransitionTargetLevel <= mFinalLevel) {
                    advanceToNextStage();
                    mStageTransitionPhase = StageTransitionPhase::FadeIn;
                    mStageTransitionTimer = mStageFadeDuration;
                    mStageBannerText.setString("STAGE " + std::to_string(mCurrentLevel));
                } else {
                    mIsStageTransitioning = false;
                    mStageTransitionPhase = StageTransitionPhase::None;
                    mIsGameOver = true;
                    mGameOverText.setString("ALL CLEAR\nPress R to Restart");
                    sf::FloatRect textRect = mGameOverText.getLocalBounds();
                    mGameOverText.setOrigin(textRect.left + textRect.width / 2.0f,
                                            textRect.top + textRect.height / 2.0f);
                    mGameOverText.setPosition(GameWidth / 2.0f, GameHeight / 2.0f);
                }
            } else if (mStageTransitionPhase == StageTransitionPhase::FadeIn) {
                mIsStageTransitioning = false;
                mStageTransitionPhase = StageTransitionPhase::None;
                mStageBannerText.setString("");
            }
        }
    }

    if (mMissRecoveryTimer > sf::Time::Zero) {
        mMissRecoveryTimer -= deltaTime;
        if (mMissRecoveryTimer < sf::Time::Zero) {
            mMissRecoveryTimer = sf::Time::Zero;
        }
    }

    if (mGrazeChainTimer > sf::Time::Zero) {
        mGrazeChainTimer -= deltaTime;
        if (mGrazeChainTimer <= sf::Time::Zero) {
            mGrazeChainTimer = sf::Time::Zero;
            mGrazeChain = 0;
        }
    }

    if (mGrazeFlashTimer > sf::Time::Zero) {
        mGrazeFlashTimer -= deltaTime;
        if (mGrazeFlashTimer < sf::Time::Zero) {
            mGrazeFlashTimer = sf::Time::Zero;
        }
    }

    // Update Level Time and Score
    mLevelTime += deltaTime;
    
    // Update Level Manager
    mLevelManager->update(deltaTime);
    
    static float scoreAccumulator = 0.f;
    scoreAccumulator += deltaTime.asSeconds() * 10.f; // 10 points per second
    if (scoreAccumulator >= 1.f) {
        mScore += static_cast<int>(scoreAccumulator);
        scoreAccumulator -= static_cast<int>(scoreAccumulator);
    }

    mPlayer->update(deltaTime);

    // Spell Damage
    // Removed old full screen damage logic

    // Keep player inside game bounds
    sf::Vector2f pos = mPlayer->getPosition();
    if (pos.x < 10.f) pos.x = 10.f;
    if (pos.x > GameWidth - 10.f) pos.x = GameWidth - 10.f;
    if (pos.y < 10.f) pos.y = 10.f;
    if (pos.y > GameHeight - 10.f) pos.y = GameHeight - 10.f;
    mPlayer->setPosition(pos);

    // update fire timer
    mFireTimer -= deltaTime;
    mHomingFireTimer -= deltaTime;
    
    // update bullets
    for (auto& bullet : mBullets) {
        if (bullet.getType() == Bullet::Type::Homing && !bullet.isEnemyBullet()) {
            // Find nearest enemy
            Entity* nearestEnemy = nullptr;
            float minDistanceSq = std::numeric_limits<float>::max();
            sf::Vector2f bulletPos = bullet.getPosition();

            // Check normal enemies
            for (auto& enemy : mEnemies) {
                if (enemy->isDestroyed()) continue;
                if (enemy->getPosition().y < 0) continue; // Don't target off-screen enemies

                float dx = enemy->getPosition().x - bulletPos.x;
                float dy = enemy->getPosition().y - bulletPos.y;
                float distSq = dx*dx + dy*dy;
                if (distSq < minDistanceSq) {
                    minDistanceSq = distSq;
                    nearestEnemy = enemy.get();
                }
            }
            
            // Check Boss (Boss is also in mEnemies, but mActiveBoss pointer is handy if we treat it special)
            // Since Boss is in mEnemies, the loop above covers it.
            // However, if Boss has multiple parts or we want to prioritize it, we can check.
            // For now, nearest is fine.

            if (nearestEnemy) {
                sf::Vector2f targetPos = nearestEnemy->getPosition();
                sf::Vector2f direction = targetPos - bulletPos;
                float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
                if (length > 0) {
                    direction /= length;
                    constexpr float homingSpeed = 700.f;
                    constexpr float closeLockDistance = 26.f;
                    float deltaSeconds = std::max(0.0001f, deltaTime.asSeconds());

                    sf::Vector2f currentVel = bullet.getVelocity();
                    float currentSpeed = std::sqrt(currentVel.x * currentVel.x + currentVel.y * currentVel.y);

                    if (length <= closeLockDistance) {
                        float arrivalSpeed = std::min(homingSpeed, length / deltaSeconds);
                        bullet.setVelocity(direction * arrivalSpeed);
                    } else {
                        sf::Vector2f currentDir = direction;
                        if (currentSpeed > 0.001f) {
                            currentDir = currentVel / currentSpeed;
                        }

                        float dot = currentDir.x * direction.x + currentDir.y * direction.y;
                        dot = std::clamp(dot, -1.f, 1.f);
                        float angle = std::acos(dot);
                        float maxTurn = 7.5f * deltaSeconds;
                        float blend = (angle > 0.0001f) ? std::min(1.f, maxTurn / angle) : 1.f;

                        sf::Vector2f steerDir = currentDir + (direction - currentDir) * blend;
                        float steerLen = std::sqrt(steerDir.x * steerDir.x + steerDir.y * steerDir.y);
                        if (steerLen > 0.0001f) {
                            steerDir /= steerLen;
                        } else {
                            steerDir = direction;
                        }

                        bullet.setVelocity(steerDir * homingSpeed);
                    }
                }
            }
        }
        bullet.update(deltaTime);
    }

    // remove off-screen bullets
    mBullets.erase(std::remove_if(mBullets.begin(), mBullets.end(),
        [](const Bullet& b) {
            if (!b.isActive()) return true;
            sf::Vector2f pos = b.getPosition();
            return pos.y < -50.f || pos.y > GameHeight + 50.f || pos.x < -50.f || pos.x > GameWidth + 50.f;
        }), mBullets.end());

    // spawn enemies
    // spawnEnemies(deltaTime); // Disabled random spawning in favor of LevelManager

    // update enemies
    for (auto& enemy : mEnemies) {
        enemy->setDifficultyScale(1.0f);
        enemy->update(deltaTime);
        enemy->tryShoot(deltaTime, mBullets, mPlayer->getPosition());
    }

    // During boss phase transitions, keep the screen clean and readable.
    if (mActiveBoss && mActiveBoss->isTransitioning()) {
        for (auto& b : mBullets) {
            if (b.isEnemyBullet()) {
                b.destroy();
            }
        }
    }

    // Check for Boss Phase Completion (Moved from collision loop to handle timeouts too)
    if (mActiveBoss) {
        // Check if boss is destroyed OR phase completed
        if (mActiveBoss->checkPhaseCompletion() || (mActiveBoss->isDestroyed() && mActiveBoss->getRemainingLives() == 0)) {
            // Clear all enemy bullets
            for (auto& b : mBullets) {
                if (b.isEnemyBullet()) {
                    b.destroy(); 
                }
            }

            // Only drop items if not fully destroyed (or handle final drops differently if needed)
            if (!mActiveBoss->isDestroyed()) {
                // Boss phase defeated, drop items based on boss config
                DropData drops = mActiveBoss->getPhaseDrops();
                
                auto spawnItem = [&](Item::Type type) {
                    float offsetX = static_cast<float>(rand() % 61 - 30);
                    float offsetY = static_cast<float>(rand() % 61 - 30);
                    mItems.push_back(std::make_unique<Item>(type, mActiveBoss->getPosition().x + offsetX, mActiveBoss->getPosition().y + offsetY));
                };
                
                for (int i = 0; i < drops.powerItems; ++i) spawnItem(Item::Power);
                for (int i = 0; i < drops.scoreItems; ++i) spawnItem(Item::Score);
                
                // Bonus score for phase clear
                mScore += drops.scoreBonus;
            }
        }
    }

    // update items
    const float itemAutoCollectLine = 160.f;
    const bool isAutoCollecting = mPlayer->getPosition().y <= itemAutoCollectLine;
    const bool isMissRecoveryActive = mMissRecoveryTimer > sf::Time::Zero;
    for (auto& item : mItems) {
        if (!item->isActive()) continue;

        if (isAutoCollecting) {
            item->startAttracting();
        } else if (isMissRecoveryActive && item->getType() == Item::Power) {
            item->startAttracting();
        }

        if (item->isAttracting()) {
            sf::Vector2f toPlayer = mPlayer->getPosition() - item->getPosition();
            float length = std::sqrt(toPlayer.x * toPlayer.x + toPlayer.y * toPlayer.y);
            if (length > 0.001f) {
                sf::Vector2f direction = toPlayer / length;
                float typeFactor = 1.0f;
                if (item->getType() == Item::Power) typeFactor = 1.15f;
                else if (item->getType() == Item::Score) typeFactor = 1.0f;
                else if (item->getType() == Item::Spell) typeFactor = 0.9f;
                else if (item->getType() == Item::Health) typeFactor = 0.85f;

                if (isMissRecoveryActive && item->getType() == Item::Power) {
                    typeFactor *= 1.25f;
                }

                float baseSpeed = item->isCollecting() ? 950.f : 420.f;
                float pullSpeed = std::min(item->isCollecting() ? 1200.f : 760.f, baseSpeed + length * (item->isCollecting() ? 3.2f : 1.9f));
                pullSpeed *= typeFactor;
                item->setVelocity(direction * pullSpeed);
            }
        } else {
            sf::Vector2f itemVelocity = item->getVelocity();
            if (itemVelocity.y < 120.f) {
                item->setVelocity(0.f, 150.f);
            }
        }
        item->update(deltaTime);
    }

    // update spells
    for (auto& spell : mSpells) {
        spell->update(deltaTime);
    }

    // Remove destroyed enemies and items
    mEnemies.erase(std::remove_if(mEnemies.begin(), mEnemies.end(),
        [this](const std::unique_ptr<Enemy>& e) {
            bool destroyed = e->isDestroyed() || e->getPosition().y > GameHeight + 50.f;
            if (destroyed && e.get() == mActiveBoss) {
                // Boss Final Death Drops
                int powerDrops = 50;
                int scoreDrops = 50;
                
                auto spawnItem = [&](Item::Type type, int count) {
                    for (int i = 0; i < count; ++i) {
                        float offsetX = static_cast<float>(rand() % 101 - 50);
                        float offsetY = static_cast<float>(rand() % 101 - 50);
                        mItems.push_back(std::make_unique<Item>(type, e->getPosition().x + offsetX, e->getPosition().y + offsetY));
                    }
                };

                spawnItem(Item::Power, powerDrops);
                spawnItem(Item::Score, scoreDrops);
                spawnItem(Item::Spell, 1);
                spawnItem(Item::Health, 1);

                mActiveBoss = nullptr;
            }
            return destroyed;
        }), mEnemies.end());

    mItems.erase(std::remove_if(mItems.begin(), mItems.end(),
        [](const std::unique_ptr<Item>& i) {
            if (!i->isActive()) return true;
            sf::Vector2f pos = i->getPosition();
            return pos.y > GameHeight + 120.f || pos.y < -220.f || pos.x < -220.f || pos.x > GameWidth + 220.f;
        }), mItems.end());

    mSpells.erase(std::remove_if(mSpells.begin(), mSpells.end(),
        [](const std::unique_ptr<Spell>& s) {
            return s->isFinished();
        }), mSpells.end());

    if (!mIsStageTransitioning && !mActiveBoss && mEnemies.empty() && mLevelManager->isTimelineFinished()) {
        beginStageTransition();
    }

    checkCollisions();
    if (mScore > mHiScore) {
        mHiScore = mScore;
    }
    updateStatistics(deltaTime);
}

// Update UI statistics
void Game::updateStatistics(sf::Time deltaTime) {
    mHiScoreText.setString("HiScore: " + std::to_string(mHiScore));
    mScoreText.setString("Score: " + std::to_string(mScore));
    mLivesText.setString("Lives: " + std::to_string(mPlayer->getLives()));
    mBombsText.setString("Spells: " + std::to_string(mPlayer->getSpells()));
    
    // Format power to 2 decimal places
    char buffer[16];
    snprintf(buffer, sizeof(buffer), "Power: %.2f", mPlayer->getPower());
    mPowerText.setString(buffer);

    mGrazeText.setString("Graze: " + std::to_string(mGrazeCount) + "  x" + std::to_string(std::max(1, mGrazeChain)));
    if (mGrazeFlashTimer > sf::Time::Zero) {
        mGrazeText.setFillColor(sf::Color(160, 255, 255));
    } else {
        mGrazeText.setFillColor(sf::Color::White);
    }

    // Format time
    int totalSeconds = static_cast<int>(mLevelTime.asSeconds());
    int minutes = totalSeconds / 60;
    int seconds = totalSeconds % 60;
    char timeBuffer[16];
    snprintf(timeBuffer, sizeof(timeBuffer), "Stage %d  %02d:%02d", mCurrentLevel, minutes, seconds);
    mTimeText.setString(timeBuffer);
}

void Game::render() {
    mWindow.clear(sf::Color::Black);

    // Draw Game Area
    mWindow.setView(mGameView);
    
    // Draw Items (Bottom layer)
    for (const auto& item : mItems) {
        item->draw(mWindow);
    }
    
    for (const auto& spell : mSpells) {
        spell->draw(mWindow);
    }
    
    // Draw Enemies
    for (const auto& enemy : mEnemies) {
        enemy->draw(mWindow);
        // enemy->drawHitbox(mWindow); // Debug: Draw hitbox
    }
    
    // Draw Player
    mPlayer->draw(mWindow);
    
    // Draw Bullets (Top layer)
    for (const auto& bullet : mBullets) {
        bullet.draw(mWindow);
    }

    // Draw Game Over Text
    if (mIsGameOver) {
        mWindow.draw(mGameOverText);
    }

    if (mIsStageTransitioning) {
        float bannerAlpha = 255.f;
        float bannerYOffset = 0.f;
        float bannerScale = 1.f;

        if (mStageTransitionPhase == StageTransitionPhase::FreeMove) {
            float denom = std::max(0.001f, mStageFreeMoveDuration.asSeconds());
            float p = 1.f - std::clamp(mStageTransitionTimer.asSeconds() / denom, 0.f, 1.f);
            bannerYOffset = -14.f * p;
            bannerScale = 1.08f - 0.08f * p;
            if (p < 0.25f) {
                bannerAlpha = 255.f * (p / 0.25f);
            } else if (p > 0.75f) {
                bannerAlpha = 255.f * ((1.f - p) / 0.25f);
            }
        } else if (mStageTransitionPhase == StageTransitionPhase::FadeOut) {
            float denom = std::max(0.001f, mStageFadeDuration.asSeconds());
            float p = 1.f - std::clamp(mStageTransitionTimer.asSeconds() / denom, 0.f, 1.f);
            bannerYOffset = -14.f - 10.f * p;
            bannerScale = 1.02f - 0.06f * p;
            bannerAlpha = 200.f * (1.f - p);
        } else if (mStageTransitionPhase == StageTransitionPhase::FadeIn) {
            float denom = std::max(0.001f, mStageFadeDuration.asSeconds());
            float p = 1.f - std::clamp(mStageTransitionTimer.asSeconds() / denom, 0.f, 1.f);
            bannerYOffset = 10.f - 14.f * p;
            bannerScale = 1.12f - 0.12f * p;
            bannerAlpha = 255.f * (1.f - p);
        }

        mStageBannerText.setFillColor(sf::Color(255, 255, 255, static_cast<sf::Uint8>(std::clamp(bannerAlpha, 0.f, 255.f))));
        mStageBannerText.setScale(bannerScale, bannerScale);
        sf::FloatRect bounds = mStageBannerText.getLocalBounds();
        mStageBannerText.setOrigin(bounds.left + bounds.width / 2.f, bounds.top + bounds.height / 2.f);
        mStageBannerText.setPosition(GameWidth / 2.f, GameHeight / 2.f + bannerYOffset);
        mWindow.draw(mStageBannerText);

        float alpha = 0.f;
        if (mStageTransitionPhase == StageTransitionPhase::FadeOut) {
            float denom = std::max(0.001f, mStageFadeDuration.asSeconds());
            float progress = 1.f - std::clamp(mStageTransitionTimer.asSeconds() / denom, 0.f, 1.f);
            alpha = progress * 255.f;
        } else if (mStageTransitionPhase == StageTransitionPhase::FadeIn) {
            float denom = std::max(0.001f, mStageFadeDuration.asSeconds());
            float progress = std::clamp(mStageTransitionTimer.asSeconds() / denom, 0.f, 1.f);
            alpha = progress * 255.f;
        }

        if (alpha > 0.f) {
            sf::RectangleShape fadeOverlay(sf::Vector2f(GameWidth, GameHeight));
            fadeOverlay.setPosition(0.f, 0.f);
            fadeOverlay.setFillColor(sf::Color(0, 0, 0, static_cast<sf::Uint8>(std::clamp(alpha, 0.f, 255.f))));
            mWindow.draw(fadeOverlay);
        }
    }

    // Draw Boss UI (Overlay on Game View)
    if (mActiveBoss && !mActiveBoss->isDestroyed()) {
        mWindow.setView(mGameView); // Switch to Game View for Boss UI overlay
        
        // Boss Health Bar (Top)
        float hpPercent = mActiveBoss->getHealthPercentage();
        float splitPoint = mActiveBoss->getHealthBarSplitPoint();
        float barWidth = GameWidth - 40.f;
        
        // Background
        sf::RectangleShape hpBarBg(sf::Vector2f(barWidth, 8.f));
        hpBarBg.setPosition(20.f, 20.f);
        hpBarBg.setFillColor(sf::Color(100, 0, 0, 150));
        mWindow.draw(hpBarBg);

        // Foreground
        sf::RectangleShape hpBar(sf::Vector2f(barWidth * hpPercent, 8.f));
        hpBar.setPosition(20.f, 20.f);
        hpBar.setFillColor(mActiveBoss->isTransitioning() ? sf::Color(255, 200, 80) : sf::Color::Red);
        mWindow.draw(hpBar);

        // Separator Line (Visual split between Spell and Non-Spell)
        sf::RectangleShape separator(sf::Vector2f(2.f, 8.f));
        separator.setPosition(20.f + barWidth * splitPoint, 20.f);
        separator.setFillColor(sf::Color::White);
        mWindow.draw(separator);
        
        // Remaining Lives (Circles below bar)
        int lives = mActiveBoss->getRemainingLives();
        for (int i = 0; i < lives; ++i) {
            sf::CircleShape lifeDot(4.f);
            lifeDot.setFillColor(sf::Color::Red);
            lifeDot.setPosition(20.f + i * 12.f, 32.f);
            mWindow.draw(lifeDot);
        }

        // Spell Card Name (Top Left)
        if (!mActiveBoss->isTransitioning() && mActiveBoss->isSpellCardActive()) {
            sf::Text spellNameText;
            spellNameText.setFont(mFont);
            spellNameText.setString(mActiveBoss->getCurrentSpellName());
            spellNameText.setCharacterSize(18);
            spellNameText.setFillColor(sf::Color::White);
            spellNameText.setOutlineColor(sf::Color::Black);
            spellNameText.setOutlineThickness(1.f);
            spellNameText.setPosition(20.f, 40.f);
            
            // Left align
            spellNameText.setOrigin(0.f, 0.f);
            
            mWindow.draw(spellNameText);
        }

        // Timer (Top Right)
        sf::Text bossTimerText;
        bossTimerText.setFont(mFont);
        char timerBuf[16];
        snprintf(timerBuf, sizeof(timerBuf), "%.0f", mActiveBoss->getRemainingTime());
        bossTimerText.setString(timerBuf);
        bossTimerText.setCharacterSize(24);
        bossTimerText.setFillColor(sf::Color::White);
        bossTimerText.setOutlineColor(sf::Color::Black);
        bossTimerText.setOutlineThickness(1.f);
        bossTimerText.setPosition(GameWidth - 40.f, 20.f); // Near HP bar
        // mWindow.draw(bossTimerText); // Timer is usually near the boss or top right
        
        // Let's put timer near the boss for better visibility or top right
        bossTimerText.setPosition(GameWidth - 50.f, 35.f);
        mWindow.draw(bossTimerText);

        if (mActiveBoss->isTransitioning()) {
            sf::Text transitionText;
            transitionText.setFont(mFont);
            transitionText.setString("PHASE TRANSITION");
            transitionText.setCharacterSize(20);
            transitionText.setFillColor(sf::Color(255, 240, 180));
            transitionText.setOutlineColor(sf::Color::Black);
            transitionText.setOutlineThickness(1.f);
            sf::FloatRect tr = transitionText.getLocalBounds();
            transitionText.setOrigin(tr.left + tr.width / 2.f, tr.top + tr.height / 2.f);
            transitionText.setPosition(GameWidth / 2.f, 58.f);
            mWindow.draw(transitionText);

            sf::RectangleShape transBg(sf::Vector2f(220.f, 4.f));
            transBg.setFillColor(sf::Color(80, 80, 80, 200));
            transBg.setPosition((GameWidth - 220.f) * 0.5f, 76.f);
            mWindow.draw(transBg);

            sf::RectangleShape transFg(sf::Vector2f(220.f * mActiveBoss->getTransitionProgress(), 4.f));
            transFg.setFillColor(sf::Color(255, 220, 120));
            transFg.setPosition((GameWidth - 220.f) * 0.5f, 76.f);
            mWindow.draw(transFg);
        }

        // Boss Position Indicator (Bottom)
        sf::ConvexShape indicator;
        indicator.setPointCount(3);
        indicator.setPoint(0, sf::Vector2f(0.f, 0.f));
        indicator.setPoint(1, sf::Vector2f(10.f, 10.f));
        indicator.setPoint(2, sf::Vector2f(-10.f, 10.f));
        indicator.setFillColor(sf::Color(200, 0, 0, 200)); // Red
        indicator.setPosition(mActiveBoss->getPosition().x, GameHeight - 10.f);
        mWindow.draw(indicator);
    }

    // Draw UI Area (Sidebar)
    mWindow.setView(mUiView);
    mWindow.draw(mSidebarBackground);
    mWindow.draw(mHiScoreText);
    mWindow.draw(mScoreText);
    mWindow.draw(mLivesText);
    mWindow.draw(mBombsText);
    mWindow.draw(mPowerText);
    mWindow.draw(mGrazeText);
    mWindow.draw(mTimeText);

    mWindow.display();
}

void Game::spawnEnemies(sf::Time deltaTime) {
    mSpawnTimer += deltaTime;
    if (mSpawnTimer > sf::seconds(1.f)) {
        mSpawnTimer = sf::Time::Zero;
        
        // Random X position
        float x = static_cast<float>(rand() % static_cast<int>(GameWidth - 40) + 20);
        
        // Random type with weights
        int r = rand() % 20;
        Enemy::Type type;
        if (r == 0) type = Enemy::Elite;      // 5% chance
        else if (r < 5) type = Enemy::Tank;   // 20% chance
        else if (r < 10) type = Enemy::Sniper;  // 25% chance
        else type = Enemy::Basic;             // 50% chance

        mEnemies.push_back(std::make_unique<Enemy>(type, x, -50.f));
    }
}

void Game::checkCollisions() {
    // Player collision with Enemies
    sf::FloatRect playerHitbox = mPlayer->getHitboxBounds();

    auto handlePlayerMiss = [&]() -> bool {
        int lives = mPlayer->getLives();
        if (lives > 0) {
            float previousPower = mPlayer->getPower();
            float targetPower = 3.0f;
            float lostPower = std::max(0.0f, previousPower - targetPower);

            mPlayer->setLives(lives - 1);
            mPlayer->setPower(targetPower);
            mPlayer->setSpells(2);
            mPlayer->reset(GameWidth / 2.f, GameHeight - 100.f);
            mPlayer->setInvincible(sf::seconds(3.0f));
            mMissRecoveryTimer = sf::seconds(5.0f);
            mGrazeChain = 0;
            mGrazeChainTimer = sf::Time::Zero;

            int droppedPowerItems = std::clamp(static_cast<int>(lostPower / 0.05f), 0, 24);
            sf::Vector2f center = mPlayer->getPosition();
            for (int i = 0; i < droppedPowerItems; ++i) {
                auto dropped = std::make_unique<Item>(Item::Power, center.x, center.y - 10.f);
                float vx = static_cast<float>((rand() % 401) - 200);
                float vy = -static_cast<float>(180 + (rand() % 120));
                dropped->setVelocity(vx, vy);
                mItems.push_back(std::move(dropped));
            }

            for (auto& b : mBullets) {
                if (b.isEnemyBullet() && b.getPosition().y > GameHeight / 2.f) {
                    b.destroy();
                }
            }
            return true;
        }

        mIsGameOver = true;
        return true;
    };

    for (auto& enemy : mEnemies) {
        if (enemy->isDestroyed()) continue;
        
        sf::FloatRect enemyBounds = enemy->getBounds();

        // Check collision between Player and Enemy
        if (playerHitbox.intersects(enemyBounds)) {
            if (mPlayer->isSpellActive()) {
                // Invincible
            } else {
                enemy->takeDamage(100); // Destroy enemy
                if (handlePlayerMiss()) return;
            }
        }
        
        // Check collision with bullets (Player Bullets vs Enemy)
        for (auto& bullet : mBullets) {
            if (bullet.isEnemyBullet()) continue;
            if (!bullet.isActive()) continue;
            if (bullet.getPosition().y < -50.f) continue; // Skip dead bullets

            if (enemyBounds.intersects(bullet.getBounds())) {
                enemy->takeDamage(bullet.getDamage());
                bullet.destroy();
                
                if (enemy->isDestroyed()) {
                    mScore += 100 * (enemy->getType() + 1);
                    
                    int powerDrops = 0;
                    int scoreDrops = 0;
                    bool dropSpell = false;
                    bool dropHealth = false;

                    switch (enemy->getType()) {
                        case Enemy::Basic: powerDrops = 1; scoreDrops = 1; break;
                        case Enemy::Sniper:  powerDrops = 2; scoreDrops = 3; break;
                        case Enemy::Tank:  powerDrops = 5; scoreDrops = 5; break;
                        case Enemy::Elite: 
                            powerDrops = 10; scoreDrops = 10; 
                            dropSpell = true; 
                            if (rand() % 5 == 0) dropHealth = true; 
                            break;
                    }

                    // Boss specific drops (Final death)
                    if (enemy.get() == mActiveBoss) {
                        powerDrops = 50; // Huge drop
                        scoreDrops = 50;
                        dropSpell = true;
                        dropHealth = true;
                    }

                    auto spawnItem = [&](Item::Type type) {
                        float offsetX = static_cast<float>(rand() % 41 - 20);
                        float offsetY = static_cast<float>(rand() % 41 - 20);
                        mItems.push_back(std::make_unique<Item>(type, enemy->getPosition().x + offsetX, enemy->getPosition().y + offsetY));
                    };

                    for (int i = 0; i < powerDrops; ++i) spawnItem(Item::Power);
                    for (int i = 0; i < scoreDrops; ++i) spawnItem(Item::Score);
                    if (dropSpell) spawnItem(Item::Spell);
                    if (dropHealth) spawnItem(Item::Health);

                    break; // Enemy destroyed, stop checking other bullets for this enemy
                }
            }
        }
    }

    // Check collision between Player and Enemy Bullets
    float baseGrazeMargin = mPlayer->isFocused() ? 22.f : 18.f;
    sf::Vector2f playerPos = mPlayer->getPosition();
    float playerHitboxRadius = mPlayer->getHitboxBounds().width * 0.5f;

    for (auto& bullet : mBullets) {
        if (!bullet.isEnemyBullet()) continue;
        if (!bullet.isActive()) continue;
        
        // Skip if bullet is already "removed" (off screen)
        if (bullet.getPosition().x < -50.f) continue;

        bool isDirectHit = playerHitbox.intersects(bullet.getBounds());

        // Graze Check
        if (!isDirectHit && !bullet.isGrazed() && !mPlayer->isSpellActive() && !mPlayer->isInvincible()) {
            sf::Vector2f bulletPos = bullet.getPosition();
            float dx = playerPos.x - bulletPos.x;
            float dy = playerPos.y - bulletPos.y;
            float distSq = dx*dx + dy*dy;

            float bulletRadius = bullet.getBounds().width * 0.5f;
            float grazeRadius = playerHitboxRadius + bulletRadius + baseGrazeMargin;

            if (distSq <= grazeRadius * grazeRadius) {
                bullet.graze();
                mGrazeCount++;
                mGrazeChain = std::min(999, mGrazeChain + 1);
                mBestGrazeChain = std::max(mBestGrazeChain, mGrazeChain);
                mGrazeChainTimer = sf::seconds(0.75f);
                mGrazeFlashTimer = sf::seconds(0.15f);

                int grazeBonus = 200 + std::min(1800, (mGrazeChain - 1) * 40);
                mScore += grazeBonus;
            }
        }

        if (isDirectHit) {
            if (mPlayer->isSpellActive() || mPlayer->isInvincible()) {
                // Invincible, destroy bullet
                bullet.destroy();
            } else {
                if (handlePlayerMiss()) return;
            }
        }
    }

    // Check collision between Player and Items
    sf::FloatRect playerPickupBounds = mPlayer->getBounds(); // Use larger bounds for pickup
    
    // Increase pickup range based on focus mode
    // Normal: Smaller range (15.f)
    // Focused: Larger range (60.f) - easier to collect items
    float pickupRangeExtension = mPlayer->isFocused() ? 60.f : 15.f;
    if (mMissRecoveryTimer > sf::Time::Zero) {
        pickupRangeExtension += 45.f;
    }
    
    playerPickupBounds.left -= pickupRangeExtension;
    playerPickupBounds.top -= pickupRangeExtension;
    playerPickupBounds.width += pickupRangeExtension * 2.f;
    playerPickupBounds.height += pickupRangeExtension * 2.f;

    // Check collision between Spells and Enemies
    for (auto& spell : mSpells) {
        sf::FloatRect spellBounds = spell->getBounds();
        for (auto& enemy : mEnemies) {
            if (enemy->isDestroyed()) continue;
            if (spellBounds.intersects(enemy->getBounds())) {
                int damage = 5;
                // Reduce damage to Boss during Spell Card phase (Bomb resistance)
                if (mActiveBoss && enemy.get() == mActiveBoss && mActiveBoss->isSpellCardActive()) {
                    damage = 2; 
                }
                enemy->takeDamage(damage); // Damage per frame
                
                if (enemy->isDestroyed()) {
                    mScore += 100 * (enemy->getType() + 1);
                    
                    int powerDrops = 0;
                    int scoreDrops = 0;
                    bool dropSpell = false;
                    bool dropHealth = false;

                    switch (enemy->getType()) {
                        case Enemy::Basic: powerDrops = 1; scoreDrops = 1; break;
                        case Enemy::Sniper:  powerDrops = 2; scoreDrops = 3; break;
                        case Enemy::Tank:  powerDrops = 5; scoreDrops = 5; break;
                        case Enemy::Elite: 
                            powerDrops = 10; scoreDrops = 10; 
                            dropSpell = true; 
                            if (rand() % 5 == 0) dropHealth = true; 
                            break;
                    }

                    // Boss specific drops (Final death)
                    if (enemy.get() == mActiveBoss) {
                        powerDrops = 50; // Huge drop
                        scoreDrops = 50;
                        dropSpell = true;
                        dropHealth = true;
                    }

                    auto spawnItem = [&](Item::Type type) {
                        float offsetX = static_cast<float>(rand() % 41 - 20);
                        float offsetY = static_cast<float>(rand() % 41 - 20);
                        mItems.push_back(std::make_unique<Item>(type, enemy->getPosition().x + offsetX, enemy->getPosition().y + offsetY));
                    };

                    for (int i = 0; i < powerDrops; ++i) spawnItem(Item::Power);
                    for (int i = 0; i < scoreDrops; ++i) spawnItem(Item::Score);
                    if (dropSpell) spawnItem(Item::Spell);
                    if (dropHealth) spawnItem(Item::Health);
                }
            }
        }
        
        // Check collision between Spells and Enemy Bullets (Clear bullets)
        for (auto& bullet : mBullets) {
            if (!bullet.isEnemyBullet()) continue;
            if (bullet.getPosition().x < -50.f) continue;

            if (spellBounds.intersects(bullet.getBounds())) {
                bullet.destroy();
            }
        }
    }

    for (auto& item : mItems) {
        if (!item->isActive()) continue;
        if (item->getPosition().y > GameHeight + 120.f) continue;

        if (item->isCollecting()) {
            sf::Vector2f d = mPlayer->getPosition() - item->getPosition();
            float distance = std::sqrt(d.x * d.x + d.y * d.y);
            if (distance <= 14.f) {
                if (item->getType() == Item::Power) {
                    mPlayer->increasePower(0.05f);
                    mScore += 10;
                } else if (item->getType() == Item::Score) {
                    mScore += 100;
                } else if (item->getType() == Item::Spell) {
                    mPlayer->setSpells(mPlayer->getSpells() + 1);
                } else if (item->getType() == Item::Health) {
                    mPlayer->setLives(mPlayer->getLives() + 1);
                }
                item->deactivate();
            }
            continue;
        }

        if (playerPickupBounds.intersects(item->getBounds())) {
            item->startCollecting();
        }
    }
}

void Game::resetGame() {
    mIsGameOver = false;
    mIsStageTransitioning = false;
    mStageTransitionPhase = StageTransitionPhase::None;
    mStageTransitionTimer = sf::Time::Zero;
    mStageTransitionTargetLevel = 1;
    mStageBannerText.setString("");
    mCurrentLevel = 1;
    mScore = 0;
    mGrazeCount = 0;
    mGrazeChain = 0;
    mBestGrazeChain = 0;
    mPlayer->setLives(3);
    mPlayer->setSpells(2);
    mPlayer->setPower(1.0f); // Reset power to 1.0 on new game
    mMissRecoveryTimer = sf::Time::Zero;
    mGrazeChainTimer = sf::Time::Zero;
    mGrazeFlashTimer = sf::Time::Zero;
    mGameOverText.setString("GAME OVER\nPress R to Restart");
    sf::FloatRect textRect = mGameOverText.getLocalBounds();
    mGameOverText.setOrigin(textRect.left + textRect.width / 2.0f,
                            textRect.top + textRect.height / 2.0f);
    mGameOverText.setPosition(GameWidth / 2.0f, GameHeight / 2.0f);
    mPlayer->reset(GameWidth / 2.f, GameHeight - 100.f);
    mEnemies.clear();
    mBullets.clear();
    mItems.clear();
    mSpells.clear();
    mActiveBoss = nullptr;
    mLevelManager->reset(); // Reset Level Manager
    mLevelManager->loadLevel(mCurrentLevel); // Reload current start level

    // Re-show Stage 1 title intro after restart
    mIsStageTransitioning = true;
    mStageTransitionPhase = StageTransitionPhase::FadeIn;
    mStageTransitionTimer = mStageFadeDuration + sf::seconds(0.6f);
    mStageTransitionTargetLevel = mCurrentLevel;
    mStageBannerText.setString("STAGE " + std::to_string(mCurrentLevel));
}

void Game::beginStageTransition() {
    mIsStageTransitioning = true;
    mStageTransitionPhase = StageTransitionPhase::FreeMove;
    mStageTransitionTimer = mStageFreeMoveDuration;
    mStageTransitionTargetLevel = (mCurrentLevel < mFinalLevel) ? (mCurrentLevel + 1) : mCurrentLevel;

    if (mCurrentLevel < mFinalLevel) {
        mStageBannerText.setString("STAGE " + std::to_string(mCurrentLevel) + " CLEAR");
    } else {
        mStageBannerText.setString("ALL CLEAR");
    }

    for (auto& bullet : mBullets) {
        if (bullet.isEnemyBullet()) bullet.destroy();
    }
}

void Game::advanceToNextStage() {
    mCurrentLevel = std::min(mFinalLevel, mCurrentLevel + 1);
    mLevelTime = sf::Time::Zero;
    mFireTimer = sf::Time::Zero;
    mHomingFireTimer = sf::Time::Zero;
    mSpawnTimer = sf::Time::Zero;

    mBullets.clear();
    mEnemies.clear();
    mItems.clear();
    mSpells.clear();
    mActiveBoss = nullptr;

    mLevelManager->reset();
    mLevelManager->loadLevel(mCurrentLevel);
}

Enemy* Game::spawnEnemy(Enemy::Type type, float x, float y) {
    auto enemy = std::make_unique<Enemy>(type, x, y);
    Enemy* enemyPtr = enemy.get();
    mEnemies.push_back(std::move(enemy));
    return enemyPtr;
}

void Game::spawnBoss(std::unique_ptr<Boss> boss) {
    mActiveBoss = boss.get();
    mEnemies.push_back(std::move(boss));
    mSpells.clear();
    mSpawnTimer = sf::Time::Zero;
    mFireTimer = sf::Time::Zero;
    mLevelTime = sf::Time::Zero;
}

void Game::spawnEnemyBullet(const sf::Vector2f& position, const sf::Vector2f& velocity, Bullet::Style style, int damage, sf::Time lifetime) {
    mBullets.emplace_back(position, velocity, true, damage, Bullet::Type::Straight, style, lifetime);
}

void Game::fireFanPattern(const sf::Vector2f& origin, const sf::Vector2f& target, int count, float spreadDegrees, float speed, Bullet::Style style, int damage, sf::Time lifetime) {
    if (count <= 0 || speed <= 0.f) return;

    sf::Vector2f direction = target - origin;
    float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
    if (length <= 0.0001f) {
        direction = sf::Vector2f(0.f, 1.f);
    } else {
        direction /= length;
    }

    float baseAngle = std::atan2(direction.y, direction.x);
    float spreadRad = spreadDegrees * 3.14159265f / 180.f;
    float startOffset = -spreadRad * 0.5f;
    float step = (count == 1) ? 0.f : spreadRad / static_cast<float>(count - 1);

    for (int i = 0; i < count; ++i) {
        float angle = baseAngle + startOffset + step * static_cast<float>(i);
        sf::Vector2f velocity(std::cos(angle) * speed, std::sin(angle) * speed);
        spawnEnemyBullet(origin, velocity, style, damage, lifetime);
    }
}

std::size_t Game::fireFanPatternByTag(const std::string& tag, const sf::Vector2f& target, int count, float spreadDegrees, float speed, Bullet::Style style, int damage, sf::Time lifetime) {
    if (tag.empty()) return 0;

    std::size_t affected = 0;
    for (auto& enemy : mEnemies) {
        if (!enemy || enemy->isDestroyed()) continue;
        if (enemy->getScriptTag() != tag) continue;
        fireFanPattern(enemy->getPosition(), target, count, spreadDegrees, speed, style, damage, lifetime);
        ++affected;
    }
    return affected;
}

std::size_t Game::fireAimedFanPatternByTag(const std::string& tag, int count, float spreadDegrees, float speed, Bullet::Style style, int damage, sf::Time lifetime) {
    if (tag.empty()) return 0;

    const sf::Vector2f playerPos = getPlayerPosition();
    std::size_t affected = 0;
    for (auto& enemy : mEnemies) {
        if (!enemy || enemy->isDestroyed()) continue;
        if (enemy->getScriptTag() != tag) continue;
        fireFanPattern(enemy->getPosition(), playerPos, count, spreadDegrees, speed, style, damage, lifetime);
        ++affected;
    }
    return affected;
}

    void Game::fireRingPattern(const sf::Vector2f& origin, int count, float speed, float baseAngleDegrees, Bullet::Style style, int damage, sf::Time lifetime) {
    if (count <= 0 || speed <= 0.f) return;

    float baseAngle = baseAngleDegrees * 3.14159265f / 180.f;
    float step = (2.f * 3.14159265f) / static_cast<float>(count);

    for (int i = 0; i < count; ++i) {
        float angle = baseAngle + step * static_cast<float>(i);
        sf::Vector2f velocity(std::cos(angle) * speed, std::sin(angle) * speed);
        spawnEnemyBullet(origin, velocity, style, damage, lifetime);
    }
}

std::size_t Game::fireRingPatternByTag(const std::string& tag, int count, float speed, float baseAngleDegrees, Bullet::Style style, int damage, sf::Time lifetime) {
    if (tag.empty()) return 0;

    std::size_t affected = 0;
    for (auto& enemy : mEnemies) {
        if (!enemy || enemy->isDestroyed()) continue;
        if (enemy->getScriptTag() != tag) continue;
        fireRingPattern(enemy->getPosition(), count, speed, baseAngleDegrees, style, damage, lifetime);
        ++affected;
    }
    return affected;
}

std::size_t Game::fireEmitterBurstByTag(const std::string& tag, const Enemy::ShotEmitterConfig& config, float phaseAngleDegrees) {
    if (tag.empty()) return 0;

    int count = std::max(1, config.shotsPerBurst);
    float speed = std::max(10.f, config.bulletSpeed);
    int damage = std::max(1, config.shotDamage);
    float spread = std::max(0.f, config.spreadDegrees);
    int ringWays = std::max(1, config.ringWays);

    sf::Vector2f playerPos = getPlayerPosition();
    std::size_t affected = 0;

    for (auto& enemy : mEnemies) {
        if (!enemy || enemy->isDestroyed()) continue;
        if (enemy->getScriptTag() != tag) continue;

        const sf::Vector2f origin = enemy->getPosition();
        switch (config.pattern) {
        case Enemy::AttackPattern::Down:
            for (int i = 0; i < count; ++i) {
                spawnEnemyBullet(origin, sf::Vector2f(0.f, speed), config.bulletStyle, damage, sf::Time::Zero);
            }
            break;
        case Enemy::AttackPattern::Aimed:
            for (int i = 0; i < count; ++i) {
                sf::Vector2f dir = playerPos - origin;
                float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
                if (len <= 0.0001f) {
                    dir = sf::Vector2f(0.f, 1.f);
                } else {
                    dir /= len;
                }
                spawnEnemyBullet(origin, dir * speed, config.bulletStyle, damage, sf::Time::Zero);
            }
            break;
        case Enemy::AttackPattern::FixedFan:
            fireFanPattern(origin, sf::Vector2f(config.targetX, config.targetY), count, spread, speed, config.bulletStyle, damage, sf::Time::Zero);
            break;
        case Enemy::AttackPattern::AimedFan:
            fireFanPattern(origin, playerPos, count, spread, speed, config.bulletStyle, damage, sf::Time::Zero);
            break;
        case Enemy::AttackPattern::Spread3:
            fireFanPattern(origin, sf::Vector2f(origin.x, origin.y + 1.f), 3, (spread > 0.f ? spread : 60.f), speed, config.bulletStyle, damage, sf::Time::Zero);
            break;
        case Enemy::AttackPattern::Spiral4:
            fireRingPattern(origin, 4, speed, phaseAngleDegrees, config.bulletStyle, damage, sf::Time::Zero);
            break;
        case Enemy::AttackPattern::Ring8:
            fireRingPattern(origin, ringWays, speed, phaseAngleDegrees, config.bulletStyle, damage, sf::Time::Zero);
            break;
        }

        ++affected;
    }

    return affected;
}

sf::Vector2f Game::getPlayerPosition() const {
    return mPlayer ? mPlayer->getPosition() : sf::Vector2f(300.f, 700.f);
}

std::size_t Game::forceEnemiesRetreatByTag(const std::string& tag) {
    if (tag.empty()) return 0;

    std::size_t affected = 0;
    for (auto& enemy : mEnemies) {
        if (!enemy || enemy->isDestroyed()) continue;
        if (enemy->getScriptTag() != tag) continue;
        enemy->forceRetreat();
        ++affected;
    }
    return affected;
}

std::size_t Game::forceEnemiesAttackByTag(const std::string& tag) {
    if (tag.empty()) return 0;

    std::size_t affected = 0;
    for (auto& enemy : mEnemies) {
        if (!enemy || enemy->isDestroyed()) continue;
        if (enemy->getScriptTag() != tag) continue;
        enemy->forceAttackState();
        ++affected;
    }
    return affected;
}

std::size_t Game::addShotEmitterByTag(const std::string& tag, const Enemy::ShotEmitterConfig& config) {
    if (tag.empty()) return 0;

    std::size_t affected = 0;
    for (auto& enemy : mEnemies) {
        if (!enemy || enemy->isDestroyed()) continue;
        if (enemy->getScriptTag() != tag) continue;
        enemy->addShotEmitter(config);
        ++affected;
    }
    return affected;
}

std::size_t Game::setShotEmitterEnabledByTag(const std::string& tag, const std::string& emitterName, bool enabled) {
    if (tag.empty() || emitterName.empty()) return 0;

    std::size_t affected = 0;
    for (auto& enemy : mEnemies) {
        if (!enemy || enemy->isDestroyed()) continue;
        if (enemy->getScriptTag() != tag) continue;
        if (enemy->setShotEmitterEnabled(emitterName, enabled)) {
            ++affected;
        }
    }
    return affected;
}

std::size_t Game::setAllShotEmittersEnabledByTag(const std::string& tag, bool enabled) {
    if (tag.empty()) return 0;

    std::size_t affected = 0;
    for (auto& enemy : mEnemies) {
        if (!enemy || enemy->isDestroyed()) continue;
        if (enemy->getScriptTag() != tag) continue;
        if (enemy->setAllShotEmittersEnabled(enabled)) {
            ++affected;
        }
    }
    return affected;
}

std::size_t Game::switchEnemiesPathByTag(const std::string& tag, const std::vector<sf::Vector2f>& waypoints, float speed, bool loop, sf::Time holdTime, bool easeInOut, bool useCurve, float curveTension) {
    if (tag.empty() || waypoints.empty()) return 0;

    std::size_t affected = 0;
    for (auto& enemy : mEnemies) {
        if (!enemy || enemy->isDestroyed()) continue;
        if (enemy->getScriptTag() != tag) continue;
        enemy->setWaypointPath(waypoints, speed, loop, holdTime, easeInOut, useCurve, curveTension);
        ++affected;
    }
    return affected;
}

std::size_t Game::switchEnemiesPathProfileByTag(const std::string& tag, const std::vector<sf::Vector2f>& waypoints, const std::vector<float>& segmentSpeeds, const std::vector<float>& segmentHoldsSec, bool loop, bool easeInOut, bool useCurve, float curveTension) {
    if (tag.empty() || waypoints.empty() || segmentSpeeds.empty()) return 0;

    std::size_t affected = 0;
    for (auto& enemy : mEnemies) {
        if (!enemy || enemy->isDestroyed()) continue;
        if (enemy->getScriptTag() != tag) continue;
        enemy->setWaypointPathWithProfile(waypoints, segmentSpeeds, segmentHoldsSec, loop, easeInOut, useCurve, curveTension);
        ++affected;
    }
    return affected;
}
