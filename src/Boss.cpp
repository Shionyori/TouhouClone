#include "Boss.h"
#include <cmath>
#include <iostream>
#include <map>

Boss::Boss(float x, float y)
: Enemy(Enemy::Elite, x, y)
, mCurrentAttackIndex(0)
, mTimer(sf::Time::Zero)
, mMovingToTarget(false)
, mPhaseFinished(false)
, mIsTransitioning(false)
{
    disableAutoRetreat();

    mShape.setSize(sf::Vector2f(60.f, 60.f));
    mShape.setOrigin(30.f, 30.f);
    mShape.setFillColor(sf::Color::Red);
    mShape.setOutlineThickness(3.f);
    mShape.setOutlineColor(sf::Color::White);
    
    mHitbox.setRadius(60.f); // Larger hitbox for easier hitting
    mHitbox.setOrigin(30.f, 30.f);
    
    // Initial movement
    moveTo(x, 100.f);
}

void Boss::addPhase(int nonSpellHp, int nonSpellPattern, float nonSpellDuration,
                    int spellHp, int spellPattern, float spellDuration, std::string spellName) {
    
    BossAttack nonSpell;
    nonSpell.type = BossAttackType::NonSpell;
    nonSpell.maxHp = nonSpellHp;
    nonSpell.currentHp = nonSpellHp;
    nonSpell.duration = nonSpellDuration;
    nonSpell.patternId = nonSpellPattern;
    nonSpell.name = "";
    mAttacks.push_back(nonSpell);

    BossAttack spell;
    spell.type = BossAttackType::SpellCard;
    spell.maxHp = spellHp;
    spell.currentHp = spellHp;
    spell.duration = spellDuration;
    spell.patternId = spellPattern;
    spell.name = spellName;
    mAttacks.push_back(spell);

    // Initialize HP if first
    if (mAttacks.size() == 2) {
        mHitpoints = nonSpellHp;
    }
}

void Boss::update(sf::Time deltaTime) {
    // 1. Movement logic (Calculates velocity or sets position directly)
    updateMovement(deltaTime);

    // 2. Apply Physics (Velocity -> Position)
    Entity::update(deltaTime);

    // 3. Keep boss within bounds
    sf::Vector2f pos = getPosition();
    if (pos.x < 50.f) setPosition(50.f, pos.y);
    if (pos.x > 550.f) setPosition(550.f, pos.y);

    // 4. Sync visual and hitbox with entity position
    mShape.setPosition(getPosition());
    mHitbox.setPosition(getPosition());

    // 5. Handle transition state
    if (mIsTransitioning) {
        if (!mMovingToTarget) {
            // Transition complete: Boss has reached the target position
            mIsTransitioning = false;
            mCurrentAttackIndex++;
            
            if (mCurrentAttackIndex < mAttacks.size()) {
                // Start next phase
                mHitpoints = mAttacks[mCurrentAttackIndex].maxHp;
                mTimer = sf::Time::Zero;
                onPhaseBegin(); // Notify subclass
            } else {
                // Boss defeated
                mHitpoints = 0;
            }
        }
        return; // Skip attack logic during transition
    }
    
    // 6. Attack Logic
    if (mAttacks.empty() || mCurrentAttackIndex >= mAttacks.size()) return;
    
    mTimer += deltaTime;
    
    // Check for timeout
    if (mTimer.asSeconds() >= mAttacks[mCurrentAttackIndex].duration) {
        takeDamage(mAttacks[mCurrentAttackIndex].currentHp); // Force next phase
    }
}

void Boss::updateMovement(sf::Time deltaTime) {
    if (mMovingToTarget) {
        sf::Vector2f pos = getPosition();
        sf::Vector2f dir = mTargetPos - pos;
        float dist = std::sqrt(dir.x*dir.x + dir.y*dir.y);
        
        if (dist < 5.f) {
            setPosition(mTargetPos);
            setVelocity(0.f, 0.f);
            mMovingToTarget = false;
        } else {
            dir /= dist;
            setVelocity(dir * 300.f);
        }
    }
}

DropData Boss::getPhaseDrops() const {
    // Default drops
    return {5, 5, 1000};
}

void Boss::tryShoot(sf::Time deltaTime, std::vector<Bullet>& bullets, sf::Vector2f playerPos) {
    if (mAttacks.empty() || mCurrentAttackIndex >= mAttacks.size()) return;
    
    int patternId = mAttacks[mCurrentAttackIndex].patternId;
    executePattern(patternId, deltaTime, bullets, playerPos);
}

void Boss::executePattern(int patternId, sf::Time deltaTime, std::vector<Bullet>& bullets, sf::Vector2f playerPos) {
    // Default implementation does nothing
    // Subclasses should override this
}

// ==========================================
// Specific Boss Implementations
// ==========================================

class Boss1 : public Boss {
private:
    enum Pattern {
        NonSpell1 = 1,
        Spell1 = 2,
        NonSpell2 = 3,
        Spell2 = 4
    };

    struct PatternState {
        int step = 0;
        int counter = 0;
    };
    std::map<int, PatternState> mPatternStates;

public:
    Boss1(float x, float y) : Boss(x, y) {
        setAppearance(sf::Vector2f(80.f, 80.f), sf::Color::Red);
        
        // Phase 1: Warmup -> Silent Selene
        addPhase(500, NonSpell1, 60.f, 500, Spell1, 45.f, "Forbidden Magic: Starfall");
        
        // Phase 2: More Warmup -> Starfall
        addPhase(500, NonSpell2, 60.f, 1000, Spell2, 60.f, "Moon Sign: Silent Selene");
    }

    void onPhaseBegin() override {
        mPatternStates.clear();
        // Delay before the first attack of the new phase starts.
        // This creates a "break" or "charge up" period between Non-Spell and Spell Card.
        mFireTimer = sf::seconds(2.0f); 
    }

    void executePattern(int patternId, sf::Time deltaTime, std::vector<Bullet>& bullets, sf::Vector2f playerPos) override {
        mFireTimer -= deltaTime;
        
        // Get state for current pattern
        auto& state = mPatternStates[patternId];

        if (patternId == NonSpell1) {
            if (mFireTimer <= sf::Time::Zero) {
                // Pattern 1: Simple Aimed Spread (Non-Spell-1)
                sf::Vector2f pos = getPosition();
                sf::Vector2f dir = playerPos - pos;
                float len = std::sqrt(dir.x*dir.x + dir.y*dir.y);
                if (len != 0) dir /= len;
                
                float speed = 250.f;
                
                // 5-way spread
                for (int i = -2; i <= 2; ++i) {
                    float angle = i * 0.15f; // radians
                    float c = std::cos(angle);
                    float s = std::sin(angle);
                    sf::Vector2f spreadDir(dir.x * c - dir.y * s, dir.x * s + dir.y * c);
                    bullets.push_back(Bullet(pos, spreadDir * speed, true, 1, Bullet::Type::Straight, Bullet::Style::EnemyNeedle));
                }
                
                mFireTimer = sf::seconds(0.8f);
            }
        } 
        else if (patternId == Spell1) {
            if (mFireTimer <= sf::Time::Zero) {
                // Pattern 2: Spiral (Spell Card-1)
                sf::Vector2f pos = getPosition();
                sf::Vector2f dir = playerPos - pos;
                float len = std::sqrt(dir.x*dir.x + dir.y*dir.y);
                if (len != 0) dir /= len;
                float speed = 300.f;
                // 7-way dense spread
                for (int i = -3; i <= 3; ++i) {
                    float angle = i * 0.1f; // radians
                    float c = std::cos(angle);
                    float s = std::sin(angle);
                    sf::Vector2f spreadDir(dir.x * c - dir.y * s, dir.x * s + dir.y * c);
                    bullets.push_back(Bullet(pos, spreadDir * speed, true, 1, Bullet::Type::Straight, Bullet::Style::EnemyDiamond));
                }
                
                mFireTimer = sf::seconds(0.5f);
            }
        }
        else if (patternId == NonSpell2) {
            // Pattern 3: Move-Stop-Fire Logic (non-Spell-2)
            // State 1 & 3 are "Ready to Fire" states set by updateMovement
            
            if (state.step == 1 || state.step == 3) {
                // Wait until movement finishes
                if (mMovingToTarget) return;

                if (mFireTimer <= sf::Time::Zero) {
                    sf::Vector2f pos = getPosition();
                    sf::Vector2f dir = playerPos - pos;
                    float len = std::sqrt(dir.x*dir.x + dir.y*dir.y);
                    if (len != 0) dir /= len;
                    
                    float speed = 250.f;
                    
                    // 5-way spread
                    for (int i = -2; i <= 2; ++i) {
                        float angle = i * 0.15f; // radians
                        float c = std::cos(angle);
                        float s = std::sin(angle);
                        sf::Vector2f spreadDir(dir.x * c - dir.y * s, dir.x * s + dir.y * c);
                        bullets.push_back(Bullet(pos, spreadDir * speed, true, 1, Bullet::Type::Straight, Bullet::Style::EnemyNeedle));
                    }

                    mFireTimer = sf::seconds(0.8f);

                    // Count shots and switch state
                    state.counter++;
                    if (state.counter >= 3) {
                        state.counter = 0;
                        // Switch state to move again
                        if (state.step == 1) state.step = 2; // Go Right
                        else if (state.step == 3) state.step = 0; // Go Left
                    }
                }
            }
        }
        else if (patternId == Spell2) {
            if (state.step == 0) {
                moveTo(180.f, 120.f);
                state.step = 1;
                state.counter = 0;
                mFireTimer = sf::seconds(0.35f);
            }

            if (mMovingToTarget) return;

            if (mFireTimer <= sf::Time::Zero) {
                // Leave a stationary ring at current position
                sf::Vector2f pos = getPosition();
                const int ringCount = 12;
                for (int i = 0; i < ringCount; ++i) {
                    float angle = (6.2831853f / ringCount) * static_cast<float>(i);
                    sf::Vector2f staticVel(std::cos(angle) * 0.f, std::sin(angle) * 0.f);
                    bullets.push_back(Bullet(pos, staticVel, true, 1, Bullet::Type::Straight, Bullet::Style::EnemyDiamond, sf::seconds(6.0f)));
                }

                // Add a focused aimed fan to pressure player
                sf::Vector2f dir = playerPos - pos;
                float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
                if (len > 0.f) dir /= len;
                float speed = 260.f;
                for (int i = -3; i <= 3; ++i) {
                    float offset = i * 0.12f;
                    float c = std::cos(offset);
                    float s = std::sin(offset);
                    sf::Vector2f spreadDir(dir.x * c - dir.y * s, dir.x * s + dir.y * c);
                    bullets.push_back(Bullet(pos, spreadDir * speed, true, 1, Bullet::Type::Straight, Bullet::Style::EnemyNeedle));
                }

                // Move to next point and repeat
                static const sf::Vector2f points[3] = {
                    sf::Vector2f(180.f, 120.f),
                    sf::Vector2f(420.f, 120.f),
                    sf::Vector2f(300.f, 190.f)
                };
                state.counter = (state.counter + 1) % 3;
                moveTo(points[state.counter].x, points[state.counter].y);
                mFireTimer = sf::seconds(0.95f);
            }
        }
    }
    
    void updateMovement(sf::Time deltaTime) override {
        // 1. Handle generic "Move To" logic (e.g. phase reset)
        Boss::updateMovement(deltaTime);
        if (mMovingToTarget || mIsTransitioning) return;

        // 2. Phase-specific movement patterns
        if (mAttacks.empty() || mCurrentAttackIndex >= mAttacks.size()) return;

        int patternId = mAttacks[mCurrentAttackIndex].patternId;
        float time = mTimer.asSeconds();
        
        // Get state for current pattern
        auto& state = mPatternStates[patternId];
        
        // Base position to oscillate around
        float centerX = 300.f;
        float centerY = 100.f;

        if (patternId == NonSpell1) {
            // Non-Spell 1: Slow horizontal swaying
            float x = centerX + std::sin(time * 1.5f) * 50.f;
            setPosition(x, centerY);
            setVelocity(0.f, 0.f);
        }
        else if (patternId == Spell1) {
            // Spell 1: Circular motion
            // Start from -90 degrees (top) to match transition position (300, 100)
            // Center of ellipse is (300, 150)
            float angle = -1.5708f + time * 1.5f; // -PI/2 start
            float x = centerX + std::cos(angle) * 100.f;
            float y = centerY + 50.f + std::sin(angle) * 50.f;
            setPosition(x, y);
            setVelocity(0.f, 0.f);
        }
        else if (patternId == NonSpell2) {
            // Non-Spell 2: State Machine Movement
            // State 0: Move Left
            // State 1: At Left (Attacking)
            // State 2: Move Right
            // State 3: At Right (Attacking)
            
            if (state.step == 0) {
                moveTo(150.f, 100.f); // Move Left
                state.step = 1; // Will be effectively "At Left" when moveTo finishes
            }
            else if (state.step == 2) {
                moveTo(450.f, 100.f); // Move Right
                state.step = 3; // Will be effectively "At Right" when moveTo finishes
            }
            
            // If state.step is 1 or 3, we are waiting for executePattern to finish firing
            // and change the state back to 2 or 0.
        }
        else if (patternId == Spell2) {
            // Spell 2: Movement is controlled in executePattern via moveTo.
            // Keep current velocity unless generic moveTo is active.
        }
        
        // Ensure velocity is zero so Entity::update doesn't drift us
        setVelocity(0.f, 0.f);
    }

    DropData getPhaseDrops() const override {
        if (isSpellCardActive()) {
            return {10, 10, 2000}; // More drops for Spell Card
        } else {
            return {2, 2, 500}; // Less drops for Non-Spell
        }
    }
};

class Boss2 : public Boss {
public:
    Boss2(float x, float y) : Boss(x, y) {
        setAppearance(sf::Vector2f(80.f, 100.f), sf::Color::Blue);
        // Add phases for Boss 2 here...
    }
    
    // Override executePattern for Boss 2...
};

void Boss::setAppearance(const sf::Vector2f& size, const sf::Color& color) {
    mShape.setSize(size);
    mShape.setOrigin(size.x / 2.f, size.y / 2.f);
    mShape.setFillColor(color);
    
    // Update hitbox radius based on size (approximate)
    float radius = std::min(size.x, size.y) / 2.f;
    mHitbox.setRadius(radius);
    mHitbox.setOrigin(radius, radius);
}

std::unique_ptr<Boss> Boss::create(int bossId, float x, float y) {
    if (bossId == 1) {
        return std::make_unique<Boss1>(x, y);
    }
    else if (bossId == 2) {
        return std::make_unique<Boss2>(x, y);
    }
    
    // Default fallback
    return std::make_unique<Boss>(x, y);
}

void Boss::draw(sf::RenderWindow& window) const {
    window.draw(mShape);
    
    // Visual effect: Rotating ring
    static float rotation = 0.f;
    rotation += 2.f;
    
    float radius = 75.f;
    sf::CircleShape ring(radius);
    ring.setOrigin(radius, radius);
    ring.setPosition(getPosition());
    ring.setFillColor(sf::Color::Transparent);
    ring.setOutlineThickness(3.f);
    ring.setOutlineColor(sf::Color(255, 255, 255, 150)); // Semi-transparent white
    
    // Add some "spikes" or decoration to make rotation visible
    ring.setPointCount(6); // Hexagon ring looks cool rotating
    
    ring.setRotation(rotation);
    window.draw(ring);
}

void Boss::takeDamage(int damage) {
    if (mAttacks.empty() || mCurrentAttackIndex >= mAttacks.size()) return;
    if (mIsTransitioning) return; // Invulnerable during transition

    mAttacks[mCurrentAttackIndex].currentHp -= damage;
    
    if (mAttacks[mCurrentAttackIndex].currentHp <= 0) {
        // Start transition to next phase
        mIsTransitioning = true;
        mPhaseFinished = true; // Mark phase as finished for drops
        
        // Keep mHitpoints > 0 so Game doesn't destroy us immediately
        mHitpoints = 1; 
        
        // Move to center-top for next phase
        moveTo(300.f, 100.f); 
    } else {
        mHitpoints = mAttacks[mCurrentAttackIndex].currentHp;
    }
}

void Boss::moveTo(float x, float y) {
    mTargetPos = sf::Vector2f(x, y);
    mMovingToTarget = true;
}

bool Boss::isSpellCardActive() const {
    if (mCurrentAttackIndex < mAttacks.size()) {
        return mAttacks[mCurrentAttackIndex].type == BossAttackType::SpellCard;
    }
    return false;
}

std::string Boss::getCurrentSpellName() const {
    if (mCurrentAttackIndex < mAttacks.size()) {
        return mAttacks[mCurrentAttackIndex].name;
    }
    return "";
}

float Boss::getHealthBarSplitPoint() const {
    return 0.3f; // SpellCard takes 30% of the bar (left side)
}

float Boss::getHealthPercentage() const {
    if (mAttacks.empty() || mCurrentAttackIndex >= mAttacks.size()) return 0.f;

    const auto& currentAttack = mAttacks[mCurrentAttackIndex];
    float splitPoint = getHealthBarSplitPoint(); // 0.3
    float nonSpellWidth = 1.0f - splitPoint; // 0.7

    if (currentAttack.type == BossAttackType::NonSpell) {
        // In NonSpell: Bar includes full SpellCard part + current NonSpell part
        float currentPct = static_cast<float>(currentAttack.currentHp) / currentAttack.maxHp;
        return splitPoint + (currentPct * nonSpellWidth);
    } else {
        // In SpellCard: Bar only includes current SpellCard part
        float currentPct = static_cast<float>(currentAttack.currentHp) / currentAttack.maxHp;
        return currentPct * splitPoint;
    }
}

bool Boss::checkPhaseCompletion() {
    if (mPhaseFinished) {
        mPhaseFinished = false;
        return true;
    }
    return false;
}

float Boss::getRemainingTime() const {
    if (mCurrentAttackIndex < mAttacks.size()) {
        return std::max(0.f, mAttacks[mCurrentAttackIndex].duration - mTimer.asSeconds());
    }
    return 0.f;
}

int Boss::getRemainingLives() const {
    if (mAttacks.empty()) return 0;
    // Count how many SpellCards are left including current
    int count = 0;
    for (size_t i = mCurrentAttackIndex; i < mAttacks.size(); ++i) {
        if (mAttacks[i].type == BossAttackType::SpellCard) {
            count++;
        }
    }
    // Return total remaining spell cards (lives) including the current one
    return count;
}
