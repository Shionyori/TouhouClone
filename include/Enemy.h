#pragma once
#include "Entity.h"
#include "Bullet.h"
#include <vector>
#include <functional>
#include <string>
#include <cstddef>

class Enemy : public Entity {
public:
    enum Type {
        Basic,
        Sniper,
        Tank,
        Elite
    };

    enum class AttackPattern {
        Down,
        Aimed,
        FixedFan,
        AimedFan,
        Spread3,
        Spiral4,
        Ring8
    };

    struct ModelConfig {
        int hitpoints = 5;
        float moveSpeedY = 100.f;
    };

    struct CombatConfig {
        // Legacy compatibility wrapper: combines model + one default emitter.
        int hitpoints = 5;
        float moveSpeedY = 100.f;
        sf::Time waveInterval = sf::seconds(2.0f);
        int shotsPerBurst = 3;
        sf::Time burstInterval = sf::seconds(0.3f);
        float bulletSpeed = 200.f;
        AttackPattern attackPattern = AttackPattern::Down;
        Bullet::Style bulletStyle = Bullet::Style::EnemyOrb;
        int shotDamage = 1;
    };

    struct ShotEmitterConfig {
        std::string name = "default";
        AttackPattern pattern = AttackPattern::Down;
        sf::Time waveInterval = sf::seconds(1.2f);
        int shotsPerBurst = 1;
        sf::Time burstInterval = sf::seconds(0.15f);
        float bulletSpeed = 220.f;
        Bullet::Style bulletStyle = Bullet::Style::EnemyOrb;
        int shotDamage = 1;
        float spreadDegrees = 30.f;
        float targetX = 300.f;
        float targetY = 700.f;
        int ringWays = 8;
        float rotationStepDegrees = 8.f;
        bool enabled = true;
    };

    struct StateMachineConfig {
        sf::Time enterDuration = sf::seconds(0.8f);
        sf::Time attackDuration = sf::seconds(6.0f);
        float retreatSpeedY = 240.f;
        bool stopDuringAttack = true;
        bool enableRetreat = true;
    };

    using AttackBehavior = std::function<void(Enemy&, sf::Time, std::vector<Bullet>&, sf::Vector2f)>;

    Enemy(Type type, float x, float y);
    
    virtual void update(sf::Time deltaTime) override;
    virtual void draw(sf::RenderWindow& window) const override;
    virtual void drawHitbox(sf::RenderWindow& window) const;
    
    virtual void tryShoot(sf::Time deltaTime, std::vector<Bullet>& bullets, sf::Vector2f playerPos);
    void setDifficultyScale(float scale);
    void setModelConfig(const ModelConfig& config);
    ModelConfig getModelConfig() const;
    void setCombatConfig(const CombatConfig& config, bool disableTypeBehavior = true);
    CombatConfig getCombatConfig() const;
    void setAttackPattern(AttackPattern pattern);
    void setBulletStyle(Bullet::Style style);
    void setShotDamage(int damage);
    void clearShotEmitters();
    void addShotEmitter(const ShotEmitterConfig& config);
    std::size_t getShotEmitterCount() const;
    bool setShotEmitterEnabled(const std::string& name, bool enabled);
    bool setAllShotEmittersEnabled(bool enabled);
    void setCustomAttackBehavior(const AttackBehavior& behavior);
    void clearCustomAttackBehavior();

    void setStateMachineConfig(const StateMachineConfig& config);
    StateMachineConfig getStateMachineConfig() const;

    void setAutoRetreat(sf::Time attackDuration, float leaveSpeed = 240.f, bool enabled = true);
    void disableAutoRetreat();

    void forceRetreat();
    void forceAttackState();

    void setWaypointPath(const std::vector<sf::Vector2f>& waypoints, float speed, bool loop, sf::Time holdTime = sf::Time::Zero, bool easeInOut = false, bool useCurve = false, float curveTension = 0.0f);
    void setWaypointPathWithProfile(const std::vector<sf::Vector2f>& waypoints, const std::vector<float>& segmentSpeeds, const std::vector<float>& segmentHoldsSec, bool loop, bool easeInOut = false, bool useCurve = false, float curveTension = 0.0f);
    void clearWaypointPath();

    void setScriptTag(const std::string& tag);
    const std::string& getScriptTag() const;

    bool isDestroyed() const;
    virtual void takeDamage(int damage);
    sf::FloatRect getBounds() const; // Returns hitbox bounds
    Type getType() const { return mType; }

protected:
    Type mType;
    sf::RectangleShape mShape;
    sf::CircleShape mHitbox; // New hitbox
    int mHitpoints;
    sf::Time mFireTimer;

    // State machine for Fast enemy
    enum State {
        Entering,
        Hovering,
        Leaving
    };
    State mState;
    sf::Time mStateTimer;
    float mDifficultyScale;
    struct ShotEmitterRuntime {
        ShotEmitterConfig config;
        sf::Time fireTimer = sf::Time::Zero;
        int burstShotsLeft = 0;
        float phaseAngle = 0.f;
    };
    std::vector<ShotEmitterRuntime> mShotEmitters;
    AttackBehavior mCustomAttackBehavior;

    // Custom movement path
    bool mUseWaypointPath;
    std::vector<sf::Vector2f> mWaypointPath;
    std::size_t mCurrentWaypointIndex;
    float mWaypointSpeed;
    bool mWaypointLoop;
    sf::Time mWaypointHoldTime;
    sf::Time mWaypointHoldTimer;
    bool mWaypointEaseInOut;
    bool mWaypointHolding;
    bool mWaypointSegmentActive;
    sf::Vector2f mWaypointSegmentStart;
    sf::Vector2f mWaypointSegmentTarget;
    sf::Time mWaypointSegmentDuration;
    sf::Time mWaypointSegmentElapsed;
    std::vector<float> mWaypointSegmentSpeeds;
    std::vector<float> mWaypointSegmentHoldsSec;

    ModelConfig mModelConfig;
    float mMoveSpeedY;
    StateMachineConfig mStateMachineConfig;

    // Lifecycle: attack for a while, then retreat off-screen by default
    bool mCanAttack;
    bool mAutoRetreatEnabled;
    bool mRetreatTriggered;
    float mRetreatSpeed;
    std::string mScriptTag;
};