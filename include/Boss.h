#pragma once
#include "Enemy.h"
#include <string>
#include <vector>
#include <functional>
#include <memory>

enum class BossAttackType {
    NonSpell,
    SpellCard
};

struct BossAttack {
    BossAttackType type;
    int maxHp;
    int currentHp;
    float duration;
    std::string name; // Only for SpellCard
    int patternId;
};

struct DropData {
    int powerItems;
    int scoreItems;
    int scoreBonus;
};

struct BossTransitionConfig {
    sf::Time exitPause = sf::seconds(0.55f);
    sf::Time introPause = sf::seconds(0.9f);
    sf::Vector2f repositionTarget = sf::Vector2f(300.f, 100.f);
    float repositionSpeed = 300.f;
    float arrivalThreshold = 5.f;
};

class Boss : public Enemy {
public:
    Boss(float x, float y);
    virtual ~Boss() = default;
    
    virtual void update(sf::Time deltaTime) override;
    virtual void draw(sf::RenderWindow& window) const override;
    virtual void tryShoot(sf::Time deltaTime, std::vector<Bullet>& bullets, sf::Vector2f playerPos) override;
    virtual void takeDamage(int damage) override;
    
    // Pattern execution - can be overridden by subclasses
    virtual void executePattern(int patternId, sf::Time deltaTime, std::vector<Bullet>& bullets, sf::Vector2f playerPos);
    
    // Custom movement logic per boss
    virtual void updateMovement(sf::Time deltaTime);
    
    // Called when a new phase begins (after transition)
    virtual void onPhaseBegin() {}

    // Custom drops per boss/phase
    virtual DropData getPhaseDrops() const;

    // Factory method to create specific bosses
    static std::unique_ptr<Boss> create(int bossId, float x, float y);

    // Configuration
    void setAppearance(const sf::Vector2f& size, const sf::Color& color);

    // Add a full phase (Non-Spell + Spell Card)
    void addPhase(int nonSpellHp, int nonSpellPattern, float nonSpellDuration,
                  int spellHp, int spellPattern, float spellDuration, std::string spellName);
    void addAttack(BossAttackType type, int hp, int patternId, float duration, const std::string& name = "");

    void setTransitionConfig(const BossTransitionConfig& config);
    BossTransitionConfig getTransitionConfig() const;

    bool isSpellCardActive() const;
    std::string getCurrentSpellName() const;
    float getHealthPercentage() const;
    float getHealthBarSplitPoint() const; // Returns 0.0-1.0 where the split is
    float getRemainingTime() const;
    int getRemainingLives() const;
    bool isTransitioning() const;
    float getTransitionProgress() const;
    
    // Check if a phase was just completed (for item drops)
    bool checkPhaseCompletion();

protected:
    const BossAttack* getCurrentAttack() const;
    BossAttack* getCurrentAttackMutable();

    virtual void onTransitionBegin(int clearedAttackIndex, int nextAttackIndex) {}
    virtual void onTransitionEnd(int startedAttackIndex) {}

    enum class TransitionPhase {
        None,
        ExitPause,
        Reposition,
        IntroPause
    };

    std::vector<BossAttack> mAttacks;
    int mCurrentAttackIndex;
    sf::Time mTimer;
    bool mPhaseFinished; // Flag to track phase completion
    
    // Movement
    sf::Vector2f mTargetPos;
    bool mMovingToTarget;
    bool mIsTransitioning; // New flag for phase transition
    sf::Time mTransitionTimer; // Timer for transition duration
    BossTransitionConfig mTransitionConfig;
    TransitionPhase mTransitionPhase;
    bool mTransitionPreparedNextAttack;

    void beginTransitionToNextAttack();
    void moveTo(float x, float y);
};
