#pragma once
#include <SFML/System.hpp>
#include <vector>
#include <string>
#include <functional>
#include <unordered_map>
#include "Bullet.h"
#include "Enemy.h"

// Forward declaration
class Game;

struct LevelEvent {
    sf::Time time;
    std::function<void(Game&)> action;
    bool executed = false;
};

struct BarrageEmitter {
    enum class Kind {
        Ring,
        AimedFan
    };

    Kind kind = Kind::Ring;
    sf::Vector2f origin;
    std::string sourceTag;
    int count = 0;
    float spreadDeg = 0.f;
    float speed = 0.f;
    float angleDeg = 0.f;
    float angleStepDeg = 0.f;
    Bullet::Style style = Bullet::Style::EnemyOrb;
    int damage = 1;
    float bulletLifetimeSec = 0.f;
    sf::Time interval = sf::seconds(0.2f);
    sf::Time duration = sf::seconds(1.f);
    sf::Time elapsed = sf::Time::Zero;
    sf::Time fireTimer = sf::Time::Zero;
};

struct EnemyTemplate {
    Enemy::Type type = Enemy::Basic;
    Enemy::ModelConfig modelConfig;
    Enemy::StateMachineConfig stateMachineConfig;
    std::vector<Enemy::ShotEmitterConfig> emitters;
};

struct PathMotionProfileTemplate {
    std::vector<float> segmentSpeeds;
    std::vector<float> segmentHoldsSec;
};

struct ShotEmitterTemplate {
    Enemy::ShotEmitterConfig config;
};

struct TemplatePulseEmitter {
    std::string sourceTag;
    Enemy::ShotEmitterConfig config;
    float phaseAngleDeg = 0.f;
    sf::Time interval = sf::seconds(0.25f);
    sf::Time duration = sf::seconds(1.f);
    sf::Time elapsed = sf::Time::Zero;
    sf::Time fireTimer = sf::Time::Zero;
};

class LevelManager {
public:
    LevelManager(Game& game);
    
    void loadLevel(int levelNumber);
    void update(sf::Time deltaTime);
    void reset();
    bool isTimelineFinished() const;

private:
    Game& mGame;
    std::vector<LevelEvent> mEvents;
    std::vector<BarrageEmitter> mEmitters;
    std::unordered_map<std::string, std::vector<sf::Vector2f>> mPathTemplates;
    std::unordered_map<std::string, PathMotionProfileTemplate> mPathMotionProfiles;
    std::unordered_map<std::string, EnemyTemplate> mEnemyTemplates;
    std::unordered_map<std::string, ShotEmitterTemplate> mShotEmitterTemplates;
    std::vector<TemplatePulseEmitter> mTemplatePulseEmitters;
    sf::Time mCurrentTime;
    int mCurrentEventIndex;
    
    void loadLevelFromFile(const std::string& filename);
    void createBoss(int bossId);
};
