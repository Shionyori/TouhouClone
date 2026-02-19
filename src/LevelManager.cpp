#include "LevelManager.h"
#include "Game.h"
#include "Boss.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cmath>
#include <string>
#include <optional>

LevelManager::LevelManager(Game& game)
: mGame(game)
, mCurrentTime(sf::Time::Zero)
, mCurrentEventIndex(0)
{
}

void LevelManager::loadLevel(int levelNumber) {
    mEvents.clear();
    mEmitters.clear();
    mPathTemplates.clear();
    mPathMotionProfiles.clear();
    mEnemyTemplates.clear();
    mShotEmitterTemplates.clear();
    mTemplatePulseEmitters.clear();
    mCurrentTime = sf::Time::Zero;
    mCurrentEventIndex = 0;
    
    // 优先尝试读取源码目录下的文件（开发调试用）
    std::string sourcePath = "D:/Project/TouhouClone/assets/levels/level" + std::to_string(levelNumber) + ".txt";
    std::string relativePath = "assets/levels/level" + std::to_string(levelNumber) + ".txt";
    
    std::ifstream f(sourcePath);
    if (f.good()) {
        std::cout << "Loading level from source path: " << sourcePath << std::endl;
        loadLevelFromFile(sourcePath);
    } else {
        std::cout << "Loading level from relative path: " << relativePath << std::endl;
        loadLevelFromFile(relativePath);
    }

    std::stable_sort(mEvents.begin(), mEvents.end(), [](const LevelEvent& a, const LevelEvent& b) {
        return a.time < b.time;
    });
}

void LevelManager::update(sf::Time deltaTime) {
    mCurrentTime += deltaTime;
    
    while (mCurrentEventIndex < mEvents.size()) {
        if (mCurrentTime >= mEvents[mCurrentEventIndex].time) {
            if (!mEvents[mCurrentEventIndex].executed) {
                mEvents[mCurrentEventIndex].action(mGame);
                mEvents[mCurrentEventIndex].executed = true;
            }
            mCurrentEventIndex++;
        } else {
            break;
        }
    }

    for (auto& emitter : mEmitters) {
        emitter.elapsed += deltaTime;
        emitter.fireTimer += deltaTime;

        if (emitter.interval <= sf::Time::Zero) {
            emitter.interval = sf::seconds(0.01f);
        }

        while (emitter.fireTimer >= emitter.interval && emitter.elapsed <= emitter.duration) {
            if (emitter.kind == BarrageEmitter::Kind::Ring) {
                if (emitter.sourceTag.empty()) {
                    mGame.fireRingPattern(emitter.origin, emitter.count, emitter.speed, emitter.angleDeg, emitter.style, emitter.damage, sf::seconds(std::max(0.f, emitter.bulletLifetimeSec)));
                } else {
                    mGame.fireRingPatternByTag(emitter.sourceTag, emitter.count, emitter.speed, emitter.angleDeg, emitter.style, emitter.damage, sf::seconds(std::max(0.f, emitter.bulletLifetimeSec)));
                }
                emitter.angleDeg += emitter.angleStepDeg;
            } else if (emitter.kind == BarrageEmitter::Kind::AimedFan) {
                if (emitter.sourceTag.empty()) {
                    mGame.fireFanPattern(emitter.origin, mGame.getPlayerPosition(), emitter.count, emitter.spreadDeg, emitter.speed, emitter.style, emitter.damage, sf::seconds(std::max(0.f, emitter.bulletLifetimeSec)));
                } else {
                    mGame.fireAimedFanPatternByTag(emitter.sourceTag, emitter.count, emitter.spreadDeg, emitter.speed, emitter.style, emitter.damage, sf::seconds(std::max(0.f, emitter.bulletLifetimeSec)));
                }
            }

            emitter.fireTimer -= emitter.interval;
        }
    }

    for (auto& emitter : mTemplatePulseEmitters) {
        emitter.elapsed += deltaTime;
        emitter.fireTimer += deltaTime;

        if (emitter.interval <= sf::Time::Zero) {
            emitter.interval = sf::seconds(0.01f);
        }

        while (emitter.fireTimer >= emitter.interval && emitter.elapsed <= emitter.duration) {
            mGame.fireEmitterBurstByTag(emitter.sourceTag, emitter.config, emitter.phaseAngleDeg);
            emitter.phaseAngleDeg += emitter.config.rotationStepDegrees;
            emitter.fireTimer -= emitter.interval;
        }
    }

    mEmitters.erase(
        std::remove_if(mEmitters.begin(), mEmitters.end(), [](const BarrageEmitter& emitter) {
            return emitter.elapsed > emitter.duration;
        }),
        mEmitters.end()
    );

    mTemplatePulseEmitters.erase(
        std::remove_if(mTemplatePulseEmitters.begin(), mTemplatePulseEmitters.end(), [](const TemplatePulseEmitter& emitter) {
            return emitter.elapsed > emitter.duration;
        }),
        mTemplatePulseEmitters.end()
    );
}

void LevelManager::reset() {
    mCurrentTime = sf::Time::Zero;
    mCurrentEventIndex = 0;
    mEmitters.clear();
    mPathTemplates.clear();
    mPathMotionProfiles.clear();
    mEnemyTemplates.clear();
    mShotEmitterTemplates.clear();
    mTemplatePulseEmitters.clear();
    for (auto& event : mEvents) {
        event.executed = false;
    }
}

bool LevelManager::isTimelineFinished() const {
    return mCurrentEventIndex >= static_cast<int>(mEvents.size()) && mEmitters.empty();
}

void LevelManager::loadLevelFromFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Failed to load level file: " << filename << std::endl;
        return;
    }

    std::string line;
    float timelineCursor = 0.f;
    int lineNumber = 0;

    auto warn = [&filename](int lineNo, const std::string& message) {
        std::cerr << "[LevelScript Warning] " << filename << ":" << lineNo << " - " << message << std::endl;
    };

    auto tryParseFloat = [](const std::string& token, float& outValue) {
        try {
            size_t parsedLen = 0;
            outValue = std::stof(token, &parsedLen);
            return parsedLen == token.size();
        } catch (...) {
            return false;
        }
    };

    auto trim = [](std::string& text) {
        const std::string whitespace = " \t\r\n";
        const size_t first = text.find_first_not_of(whitespace);
        if (first == std::string::npos) {
            text.clear();
            return;
        }
        const size_t last = text.find_last_not_of(whitespace);
        text = text.substr(first, last - first + 1);
    };

    auto parseEnemyType = [](const std::string& typeStr) {
        Enemy::Type type = Enemy::Basic;
        if (typeStr == "BASIC") type = Enemy::Basic;
        else if (typeStr == "SNIPER") type = Enemy::Sniper;
        else if (typeStr == "TANK") type = Enemy::Tank;
        else if (typeStr == "ELITE") type = Enemy::Elite;
        return type;
    };

    auto parseBulletStyle = [](const std::string& styleStr) {
        Bullet::Style style = Bullet::Style::EnemyOrb;
        if (styleStr == "ORB") style = Bullet::Style::EnemyOrb;
        else if (styleStr == "NEEDLE") style = Bullet::Style::EnemyNeedle;
        else if (styleStr == "DIAMOND") style = Bullet::Style::EnemyDiamond;
        else if (styleStr == "RING") style = Bullet::Style::EnemyRing;
        return style;
    };

    auto parseAttackPattern = [](const std::string& patternStr) {
        Enemy::AttackPattern pattern = Enemy::AttackPattern::Down;
        if (patternStr == "DOWN") pattern = Enemy::AttackPattern::Down;
        else if (patternStr == "AIMED") pattern = Enemy::AttackPattern::Aimed;
        else if (patternStr == "FIXED_FAN") pattern = Enemy::AttackPattern::FixedFan;
        else if (patternStr == "AIMED_FAN") pattern = Enemy::AttackPattern::AimedFan;
        else if (patternStr == "SPREAD3") pattern = Enemy::AttackPattern::Spread3;
        else if (patternStr == "SPIRAL4") pattern = Enemy::AttackPattern::Spiral4;
        else if (patternStr == "RING8") pattern = Enemy::AttackPattern::Ring8;
        return pattern;
    };

    auto parseAndPushCommand = [this, &parseEnemyType, &parseBulletStyle, &parseAttackPattern, &warn](float time, int lineNo, const std::string& command, std::stringstream& ss) {
        auto parseRequired = [&ss, &warn, lineNo](float& outValue, const std::string& name) {
            if (!(ss >> outValue)) {
                warn(lineNo, "Missing required float parameter: " + name);
                return false;
            }
            return true;
        };

        auto parseRequiredInt = [&ss, &warn, lineNo](int& outValue, const std::string& name) {
            if (!(ss >> outValue)) {
                warn(lineNo, "Missing required int parameter: " + name);
                return false;
            }
            return true;
        };

        auto parseRequiredString = [&ss, &warn, lineNo](std::string& outValue, const std::string& name) {
            if (!(ss >> outValue)) {
                warn(lineNo, "Missing required token: " + name);
                return false;
            }
            return true;
        };

        auto applyEnemyTemplate = [](Enemy* enemy, const EnemyTemplate& enemyTemplate) {
            if (!enemy) return;

            enemy->setModelConfig(enemyTemplate.modelConfig);
            enemy->setStateMachineConfig(enemyTemplate.stateMachineConfig);
            enemy->clearShotEmitters();
            for (const auto& emitter : enemyTemplate.emitters) {
                enemy->addShotEmitter(emitter);
            }
        };

        if (command == "SPAWN") {
            warn(lineNo, "SPAWN is deprecated, prefer ENEMY_DEFINE + ENEMY_SPAWN.");
            std::string typeStr;
            float x = 0.f, y = 0.f;
            if (!parseRequiredString(typeStr, "type") || !parseRequired(x, "x") || !parseRequired(y, "y")) return;

            Enemy::Type type = parseEnemyType(typeStr);

            mEvents.push_back({sf::seconds(time), [type, x, y](Game& game) {
                game.spawnEnemy(type, x, y);
            }});
        }
        else if (command == "ENEMY_DEFINE") {
            warn(lineNo, "ENEMY_DEFINE mixes model and barrage parameters; prefer ENEMY_MODEL_DEFINE + EMITTER_DEFINE + ENEMY_TEMPLATE_BIND_EMITTER.");
            std::string templateName;
            std::string typeStr;
            int hp = 1;
            float moveSpeedY = 100.f;
            float waveIntervalSec = 2.f;
            int shotsPerBurst = 1;
            float burstIntervalSec = 0.2f;
            float bulletSpeed = 200.f;
            std::string patternStr = "DOWN";
            std::string styleStr = "ORB";
            int damage = 1;
            float enterSec = 0.8f;
            float attackSec = 6.0f;
            float retreatSpeedY = 240.f;
            int retreatEnabled = 1;

            if (!parseRequiredString(templateName, "templateName") || !parseRequiredString(typeStr, "type") ||
                !parseRequiredInt(hp, "hp") || !parseRequired(moveSpeedY, "moveSpeedY") || !parseRequired(waveIntervalSec, "waveIntervalSec") ||
                !parseRequiredInt(shotsPerBurst, "shotsPerBurst") || !parseRequired(burstIntervalSec, "burstIntervalSec") ||
                !parseRequired(bulletSpeed, "bulletSpeed") || !parseRequiredString(patternStr, "attackPattern") ||
                !parseRequiredString(styleStr, "bulletStyle") || !parseRequiredInt(damage, "damage")) return;

            EnemyTemplate enemyTemplate;
            enemyTemplate.type = parseEnemyType(typeStr);
            enemyTemplate.modelConfig.hitpoints = std::max(1, hp);
            enemyTemplate.modelConfig.moveSpeedY = moveSpeedY;

            if (!(ss >> enterSec)) {
                enterSec = 0.8f;
            }
            if (!(ss >> attackSec)) {
                attackSec = 6.0f;
            }
            if (!(ss >> retreatSpeedY)) {
                retreatSpeedY = 240.f;
            }
            if (!(ss >> retreatEnabled)) {
                retreatEnabled = 1;
            }

            enemyTemplate.stateMachineConfig.enterDuration = sf::seconds(std::max(0.f, enterSec));
            enemyTemplate.stateMachineConfig.attackDuration = sf::seconds(std::max(0.01f, attackSec));
            enemyTemplate.stateMachineConfig.retreatSpeedY = std::max(60.f, retreatSpeedY);
            enemyTemplate.stateMachineConfig.enableRetreat = (retreatEnabled != 0);
            enemyTemplate.stateMachineConfig.stopDuringAttack = (std::abs(moveSpeedY) < 0.0001f);

            Enemy::ShotEmitterConfig defaultEmitter;
            defaultEmitter.name = "default";
            defaultEmitter.pattern = parseAttackPattern(patternStr);
            defaultEmitter.waveInterval = sf::seconds(std::max(0.05f, waveIntervalSec));
            defaultEmitter.shotsPerBurst = std::max(1, shotsPerBurst);
            defaultEmitter.burstInterval = sf::seconds(std::max(0.f, burstIntervalSec));
            defaultEmitter.bulletSpeed = std::max(10.f, bulletSpeed);
            defaultEmitter.bulletStyle = parseBulletStyle(styleStr);
            defaultEmitter.shotDamage = std::max(1, damage);
            defaultEmitter.enabled = true;
            enemyTemplate.emitters.clear();
            enemyTemplate.emitters.push_back(defaultEmitter);

            mEnemyTemplates[templateName] = enemyTemplate;
        }
        else if (command == "ENEMY_MODEL_DEFINE") {
            std::string templateName;
            std::string typeStr;
            int hp = 1;
            float moveSpeedY = 100.f;
            float enterSec = 0.8f;
            float attackSec = 6.0f;
            float retreatSpeedY = 240.f;
            int retreatEnabled = 1;

            if (!parseRequiredString(templateName, "templateName") || !parseRequiredString(typeStr, "type") ||
                !parseRequiredInt(hp, "hp") || !parseRequired(moveSpeedY, "moveSpeedY")) return;

            if (!(ss >> enterSec)) {
                enterSec = 0.8f;
            }
            if (!(ss >> attackSec)) {
                attackSec = 6.0f;
            }
            if (!(ss >> retreatSpeedY)) {
                retreatSpeedY = 240.f;
            }
            if (!(ss >> retreatEnabled)) {
                retreatEnabled = 1;
            }

            EnemyTemplate enemyTemplate;
            enemyTemplate.type = parseEnemyType(typeStr);
            enemyTemplate.modelConfig.hitpoints = std::max(1, hp);
            enemyTemplate.modelConfig.moveSpeedY = moveSpeedY;
            enemyTemplate.stateMachineConfig.enterDuration = sf::seconds(std::max(0.f, enterSec));
            enemyTemplate.stateMachineConfig.attackDuration = sf::seconds(std::max(0.01f, attackSec));
            enemyTemplate.stateMachineConfig.retreatSpeedY = std::max(60.f, retreatSpeedY);
            enemyTemplate.stateMachineConfig.enableRetreat = (retreatEnabled != 0);
            enemyTemplate.stateMachineConfig.stopDuringAttack = (std::abs(moveSpeedY) < 0.0001f);
            enemyTemplate.emitters.clear();

            mEnemyTemplates[templateName] = enemyTemplate;
        }
        else if (command == "ENEMY_TEMPLATE_BIND_EMITTER") {
            std::string templateName;
            std::string emitterName;
            int enabledInt = 1;
            if (!parseRequiredString(templateName, "templateName") || !parseRequiredString(emitterName, "emitterName")) return;
            if (!(ss >> enabledInt)) {
                enabledInt = 1;
            }

            auto templateIt = mEnemyTemplates.find(templateName);
            if (templateIt == mEnemyTemplates.end()) {
                warn(lineNo, "ENEMY_TEMPLATE_BIND_EMITTER references undefined template: " + templateName);
                return;
            }

            auto emitterIt = mShotEmitterTemplates.find(emitterName);
            if (emitterIt == mShotEmitterTemplates.end()) {
                warn(lineNo, "ENEMY_TEMPLATE_BIND_EMITTER references undefined emitter: " + emitterName);
                return;
            }

            Enemy::ShotEmitterConfig config = emitterIt->second.config;
            config.enabled = (enabledInt != 0);
            templateIt->second.emitters.push_back(config);
        }
        else if (command == "ENEMY_SPAWN") {
            std::string templateName;
            float x = 0.f, y = 0.f;
            std::string tag;
            if (!parseRequiredString(templateName, "templateName") || !parseRequired(x, "x") || !parseRequired(y, "y")) return;
            if (!(ss >> tag)) {
                tag.clear();
            }

            mEvents.push_back({sf::seconds(time), [this, applyEnemyTemplate, templateName, x, y, tag, lineNo, warn](Game& game) {
                auto it = mEnemyTemplates.find(templateName);
                if (it == mEnemyTemplates.end()) {
                    warn(lineNo, "ENEMY_SPAWN references undefined template: " + templateName);
                    return;
                }

                Enemy* enemy = game.spawnEnemy(it->second.type, x, y);
                if (enemy) {
                    applyEnemyTemplate(enemy, it->second);
                    if (!tag.empty()) {
                        enemy->setScriptTag(tag);
                    }
                }
            }});
        }
        else if (command == "ENEMY_SPAWN_LINE") {
            std::string templateName;
            int count = 0;
            float startX = 0.f;
            float startY = 0.f;
            float stepX = 0.f;
            float stepY = 0.f;
            std::string tag;
            if (!parseRequiredString(templateName, "templateName") || !parseRequiredInt(count, "count") || !parseRequired(startX, "startX") ||
                !parseRequired(startY, "startY") || !parseRequired(stepX, "stepX") || !parseRequired(stepY, "stepY")) return;
            if (!(ss >> tag)) {
                tag.clear();
            }

            if (count <= 0) {
                warn(lineNo, "ENEMY_SPAWN_LINE requires count > 0");
                return;
            }

            mEvents.push_back({sf::seconds(time), [this, applyEnemyTemplate, templateName, count, startX, startY, stepX, stepY, tag, lineNo, warn](Game& game) {
                auto it = mEnemyTemplates.find(templateName);
                if (it == mEnemyTemplates.end()) {
                    warn(lineNo, "ENEMY_SPAWN_LINE references undefined template: " + templateName);
                    return;
                }

                for (int i = 0; i < count; ++i) {
                    float x = startX + stepX * static_cast<float>(i);
                    float y = startY + stepY * static_cast<float>(i);
                    Enemy* enemy = game.spawnEnemy(it->second.type, x, y);
                    if (!enemy) continue;
                    applyEnemyTemplate(enemy, it->second);
                    if (!tag.empty()) {
                        enemy->setScriptTag(tag);
                    }
                }
            }});
        }
        else if (command == "ENEMY_SPAWN_PATH") {
            std::string templateName;
            float x = 0.f, y = 0.f;
            float pathSpeed = 160.f;
            int loopFlag = 0;
            float holdSec = 0.f;
            int easeFlag = 0;
            std::string pathName;
            float curveTension = 0.f;
            std::string tag;
            if (!parseRequiredString(templateName, "templateName") || !parseRequired(x, "x") || !parseRequired(y, "y") ||
                !parseRequired(pathSpeed, "pathSpeed") || !parseRequiredInt(loopFlag, "loopFlag") || !parseRequired(holdSec, "holdSec") ||
                !parseRequiredInt(easeFlag, "easeFlag") || !parseRequiredString(pathName, "pathName")) return;

            if (!(ss >> curveTension)) {
                curveTension = 0.f;
            }
            if (!(ss >> tag)) {
                tag.clear();
            }

            mEvents.push_back({sf::seconds(time), [this, applyEnemyTemplate, templateName, x, y, pathSpeed, loopFlag, holdSec, easeFlag, pathName, curveTension, tag, lineNo, warn](Game& game) {
                auto enemyIt = mEnemyTemplates.find(templateName);
                if (enemyIt == mEnemyTemplates.end()) {
                    warn(lineNo, "ENEMY_SPAWN_PATH references undefined template: " + templateName);
                    return;
                }

                auto pathIt = mPathTemplates.find(pathName);
                if (pathIt == mPathTemplates.end() || pathIt->second.empty()) {
                    warn(lineNo, "ENEMY_SPAWN_PATH references undefined or empty path template: " + pathName);
                    return;
                }

                Enemy* enemy = game.spawnEnemy(enemyIt->second.type, x, y);
                if (enemy) {
                    applyEnemyTemplate(enemy, enemyIt->second);
                    if (!tag.empty()) {
                        enemy->setScriptTag(tag);
                    }
                    bool useEase = (easeFlag == 1);
                    bool useCurve = (easeFlag == 2);
                    enemy->setWaypointPath(pathIt->second, pathSpeed, loopFlag != 0, sf::seconds(std::max(0.f, holdSec)), useEase, useCurve, curveTension);
                }
            }});
        }
        else if (command == "ENEMY_SPAWN_PATH_LINE") {
            std::string templateName;
            int count = 0;
            float startX = 0.f, startY = 0.f;
            float stepX = 0.f, stepY = 0.f;
            float pathSpeed = 160.f;
            int loopFlag = 0;
            float holdSec = 0.f;
            int easeFlag = 0;
            std::string pathName;
            float curveTension = 0.f;
            std::string tag;

            if (!parseRequiredString(templateName, "templateName") || !parseRequiredInt(count, "count") ||
                !parseRequired(startX, "startX") || !parseRequired(startY, "startY") ||
                !parseRequired(stepX, "stepX") || !parseRequired(stepY, "stepY") ||
                !parseRequired(pathSpeed, "pathSpeed") || !parseRequiredInt(loopFlag, "loopFlag") ||
                !parseRequired(holdSec, "holdSec") || !parseRequiredInt(easeFlag, "easeFlag") ||
                !parseRequiredString(pathName, "pathName")) return;

            if (!(ss >> curveTension)) {
                curveTension = 0.f;
            }
            if (!(ss >> tag)) {
                tag.clear();
            }

            if (count <= 0) {
                warn(lineNo, "ENEMY_SPAWN_PATH_LINE requires count > 0");
                return;
            }

            mEvents.push_back({sf::seconds(time), [this, applyEnemyTemplate, templateName, count, startX, startY, stepX, stepY, pathSpeed, loopFlag, holdSec, easeFlag, pathName, curveTension, tag, lineNo, warn](Game& game) {
                auto enemyIt = mEnemyTemplates.find(templateName);
                if (enemyIt == mEnemyTemplates.end()) {
                    warn(lineNo, "ENEMY_SPAWN_PATH_LINE references undefined template: " + templateName);
                    return;
                }

                auto pathIt = mPathTemplates.find(pathName);
                if (pathIt == mPathTemplates.end() || pathIt->second.empty()) {
                    warn(lineNo, "ENEMY_SPAWN_PATH_LINE references undefined or empty path template: " + pathName);
                    return;
                }

                const std::vector<sf::Vector2f>& basePath = pathIt->second;
                const sf::Vector2f baseStart(startX, startY);

                for (int i = 0; i < count; ++i) {
                    sf::Vector2f spawnPos(startX + stepX * static_cast<float>(i), startY + stepY * static_cast<float>(i));
                    Enemy* enemy = game.spawnEnemy(enemyIt->second.type, spawnPos.x, spawnPos.y);
                    if (!enemy) continue;

                    applyEnemyTemplate(enemy, enemyIt->second);
                    if (!tag.empty()) {
                        enemy->setScriptTag(tag);
                    }

                    std::vector<sf::Vector2f> offsetPath;
                    offsetPath.reserve(basePath.size());
                    sf::Vector2f offset = spawnPos - baseStart;
                    for (const auto& point : basePath) {
                        offsetPath.push_back(point + offset);
                    }

                    bool useEase = (easeFlag == 1);
                    bool useCurve = (easeFlag == 2);
                    enemy->setWaypointPath(offsetPath, pathSpeed, loopFlag != 0, sf::seconds(std::max(0.f, holdSec)), useEase, useCurve, curveTension);
                }
            }});
        }
        else if (command == "SPAWN_CUSTOM") {
            std::string typeStr;
            float x = 0.f, y = 0.f;
            int hp = 1;
            float moveSpeedY = 100.f;
            float waveIntervalSec = 2.f;
            int shotsPerBurst = 1;
            float burstIntervalSec = 0.2f;
            float bulletSpeed = 200.f;
            std::string patternStr = "DOWN";
            std::string styleStr = "ORB";
            int damage = 1;
            float enterSec = 0.8f;
            float attackSec = 6.0f;
            float retreatSpeedY = 240.f;
            int retreatEnabled = 1;

            if (!parseRequiredString(typeStr, "type") || !parseRequired(x, "x") || !parseRequired(y, "y") ||
                !parseRequiredInt(hp, "hp") || !parseRequired(moveSpeedY, "moveSpeedY") || !parseRequired(waveIntervalSec, "waveIntervalSec") ||
                !parseRequiredInt(shotsPerBurst, "shotsPerBurst") || !parseRequired(burstIntervalSec, "burstIntervalSec") ||
                !parseRequired(bulletSpeed, "bulletSpeed") || !parseRequiredString(patternStr, "attackPattern") ||
                !parseRequiredString(styleStr, "bulletStyle") || !parseRequiredInt(damage, "damage")) return;

            Enemy::Type type = parseEnemyType(typeStr);
            Enemy::AttackPattern pattern = parseAttackPattern(patternStr);
            Bullet::Style style = parseBulletStyle(styleStr);

            if (!(ss >> enterSec)) {
                enterSec = 0.8f;
            }
            if (!(ss >> attackSec)) {
                attackSec = 6.0f;
            }
            if (!(ss >> retreatSpeedY)) {
                retreatSpeedY = 240.f;
            }
            if (!(ss >> retreatEnabled)) {
                retreatEnabled = 1;
            }

            mEvents.push_back({sf::seconds(time), [type, x, y, hp, moveSpeedY, waveIntervalSec, shotsPerBurst, burstIntervalSec, bulletSpeed, pattern, style, damage, enterSec, attackSec, retreatSpeedY, retreatEnabled](Game& game) {
                Enemy* enemy = game.spawnEnemy(type, x, y);
                if (!enemy) return;

                Enemy::CombatConfig config;
                config.hitpoints = std::max(1, hp);
                config.moveSpeedY = moveSpeedY;
                config.waveInterval = sf::seconds(std::max(0.05f, waveIntervalSec));
                config.shotsPerBurst = std::max(1, shotsPerBurst);
                config.burstInterval = sf::seconds(std::max(0.f, burstIntervalSec));
                config.bulletSpeed = std::max(10.f, bulletSpeed);
                config.attackPattern = pattern;
                config.bulletStyle = style;
                config.shotDamage = std::max(1, damage);
                enemy->setCombatConfig(config, true);

                Enemy::StateMachineConfig smConfig;
                smConfig.enterDuration = sf::seconds(std::max(0.f, enterSec));
                smConfig.attackDuration = sf::seconds(std::max(0.01f, attackSec));
                smConfig.retreatSpeedY = std::max(60.f, retreatSpeedY);
                smConfig.enableRetreat = (retreatEnabled != 0);
                smConfig.stopDuringAttack = (std::abs(moveSpeedY) < 0.0001f);
                enemy->setStateMachineConfig(smConfig);
            }});
        }
        else if (command == "SPAWN_CUSTOM_PATH_USE") {
            warn(lineNo, "SPAWN_CUSTOM_PATH_USE is deprecated, prefer SPAWN_CUSTOM_PATH_PROFILE.");
            std::string typeStr;
            float x = 0.f, y = 0.f;
            int hp = 1;
            float moveSpeedY = 100.f;
            float waveIntervalSec = 2.f;
            int shotsPerBurst = 1;
            float burstIntervalSec = 0.2f;
            float bulletSpeed = 200.f;
            std::string patternStr = "DOWN";
            std::string styleStr = "ORB";
            int damage = 1;
            float pathSpeed = 160.f;
            int loopFlag = 0;
            float holdSec = 0.f;
            int easeFlag = 0;
            std::string pathName;
            float curveTension = 0.f;
            float enterSec = 0.8f;
            float attackSec = 6.0f;
            float retreatSpeedY = 240.f;
            int retreatEnabled = 1;

            if (!parseRequiredString(typeStr, "type") || !parseRequired(x, "x") || !parseRequired(y, "y") ||
                !parseRequiredInt(hp, "hp") || !parseRequired(moveSpeedY, "moveSpeedY") || !parseRequired(waveIntervalSec, "waveIntervalSec") ||
                !parseRequiredInt(shotsPerBurst, "shotsPerBurst") || !parseRequired(burstIntervalSec, "burstIntervalSec") ||
                !parseRequired(bulletSpeed, "bulletSpeed") || !parseRequiredString(patternStr, "attackPattern") ||
                !parseRequiredString(styleStr, "bulletStyle") || !parseRequiredInt(damage, "damage") ||
                !parseRequired(pathSpeed, "pathSpeed") || !parseRequiredInt(loopFlag, "loopFlag") || !parseRequired(holdSec, "holdSec") ||
                !parseRequiredInt(easeFlag, "easeFlag") || !parseRequiredString(pathName, "pathName")) return;

            if (!(ss >> curveTension)) {
                curveTension = 0.f;
            }

            if (!(ss >> enterSec)) {
                enterSec = 0.8f;
            }
            if (!(ss >> attackSec)) {
                attackSec = 6.0f;
            }
            if (!(ss >> retreatSpeedY)) {
                retreatSpeedY = 240.f;
            }
            if (!(ss >> retreatEnabled)) {
                retreatEnabled = 1;
            }

            Enemy::Type type = parseEnemyType(typeStr);
            Enemy::AttackPattern pattern = parseAttackPattern(patternStr);
            Bullet::Style style = parseBulletStyle(styleStr);

            mEvents.push_back({sf::seconds(time), [this, type, x, y, hp, moveSpeedY, waveIntervalSec, shotsPerBurst, burstIntervalSec, bulletSpeed, pattern, style, damage, pathSpeed, loopFlag, holdSec, easeFlag, pathName, curveTension, enterSec, attackSec, retreatSpeedY, retreatEnabled, lineNo, warn](Game& game) {
                Enemy* enemy = game.spawnEnemy(type, x, y);
                if (!enemy) return;

                Enemy::CombatConfig config;
                config.hitpoints = std::max(1, hp);
                config.moveSpeedY = moveSpeedY;
                config.waveInterval = sf::seconds(std::max(0.05f, waveIntervalSec));
                config.shotsPerBurst = std::max(1, shotsPerBurst);
                config.burstInterval = sf::seconds(std::max(0.f, burstIntervalSec));
                config.bulletSpeed = std::max(10.f, bulletSpeed);
                config.attackPattern = pattern;
                config.bulletStyle = style;
                config.shotDamage = std::max(1, damage);
                enemy->setCombatConfig(config, true);

                Enemy::StateMachineConfig smConfig;
                smConfig.enterDuration = sf::seconds(std::max(0.f, enterSec));
                smConfig.attackDuration = sf::seconds(std::max(0.01f, attackSec));
                smConfig.retreatSpeedY = std::max(60.f, retreatSpeedY);
                smConfig.enableRetreat = (retreatEnabled != 0);
                smConfig.stopDuringAttack = (std::abs(moveSpeedY) < 0.0001f);
                enemy->setStateMachineConfig(smConfig);

                auto it = mPathTemplates.find(pathName);
                if (it != mPathTemplates.end() && !it->second.empty()) {
                    bool useEase = (easeFlag == 1);
                    bool useCurve = (easeFlag == 2);
                    enemy->setWaypointPath(it->second, pathSpeed, loopFlag != 0, sf::seconds(std::max(0.f, holdSec)), useEase, useCurve, curveTension);
                } else {
                    warn(lineNo, "SPAWN_CUSTOM_PATH_USE references undefined or empty path template: " + pathName);
                }
            }});
        }
        else if (command == "PATH_DEFINE") {
            std::string pathName;
            if (!parseRequiredString(pathName, "pathName")) return;

            std::vector<sf::Vector2f> waypoints;
            float px = 0.f, py = 0.f;
            while (ss >> px >> py) {
                waypoints.emplace_back(px, py);
            }

            if (!waypoints.empty()) {
                mPathTemplates[pathName] = waypoints;
            } else {
                warn(lineNo, "PATH_DEFINE requires at least one waypoint pair.");
            }
        }
        else if (command == "PATH_PROFILE_DEFINE") {
            std::string profileName;
            if (!parseRequiredString(profileName, "profileName")) return;

            PathMotionProfileTemplate profile;
            float speed = 0.f;
            float holdSec = 0.f;
            while (ss >> speed >> holdSec) {
                profile.segmentSpeeds.push_back(std::max(10.f, speed));
                profile.segmentHoldsSec.push_back(std::max(0.f, holdSec));
            }

            if (profile.segmentSpeeds.empty()) {
                warn(lineNo, "PATH_PROFILE_DEFINE requires at least one (speed, holdSec) pair.");
                return;
            }

            mPathMotionProfiles[profileName] = profile;
        }
        else if (command == "EMITTER_DEFINE") {
            std::string emitterName;
            std::string patternStr = "DOWN";
            float waveIntervalSec = 1.2f;
            int shotsPerBurst = 1;
            float burstIntervalSec = 0.15f;
            float bulletSpeed = 220.f;
            std::string styleStr = "ORB";
            int damage = 1;
            float spreadDeg = 30.f;
            float targetX = 300.f;
            float targetY = 700.f;
            int ringWays = 8;
            float rotationStepDeg = 8.f;

            if (!parseRequiredString(emitterName, "emitterName") || !parseRequiredString(patternStr, "attackPattern") ||
                !parseRequired(waveIntervalSec, "waveIntervalSec") || !parseRequiredInt(shotsPerBurst, "shotsPerBurst") ||
                !parseRequired(burstIntervalSec, "burstIntervalSec") || !parseRequired(bulletSpeed, "bulletSpeed") ||
                !parseRequiredString(styleStr, "bulletStyle") || !parseRequiredInt(damage, "damage")) return;

            if (!(ss >> spreadDeg)) {
                spreadDeg = 30.f;
            }
            if (!(ss >> targetX)) {
                targetX = 300.f;
            }
            if (!(ss >> targetY)) {
                targetY = 700.f;
            }
            if (!(ss >> ringWays)) {
                ringWays = 8;
            }
            if (!(ss >> rotationStepDeg)) {
                rotationStepDeg = 8.f;
            }

            ShotEmitterTemplate emitterTemplate;
            emitterTemplate.config.name = emitterName;
            emitterTemplate.config.pattern = parseAttackPattern(patternStr);
            emitterTemplate.config.waveInterval = sf::seconds(std::max(0.05f, waveIntervalSec));
            emitterTemplate.config.shotsPerBurst = std::max(1, shotsPerBurst);
            emitterTemplate.config.burstInterval = sf::seconds(std::max(0.f, burstIntervalSec));
            emitterTemplate.config.bulletSpeed = std::max(10.f, bulletSpeed);
            emitterTemplate.config.bulletStyle = parseBulletStyle(styleStr);
            emitterTemplate.config.shotDamage = std::max(1, damage);
            emitterTemplate.config.spreadDegrees = std::max(0.f, spreadDeg);
            emitterTemplate.config.targetX = targetX;
            emitterTemplate.config.targetY = targetY;
            emitterTemplate.config.ringWays = std::max(1, ringWays);
            emitterTemplate.config.rotationStepDegrees = rotationStepDeg;
            emitterTemplate.config.enabled = true;

            mShotEmitterTemplates[emitterName] = emitterTemplate;
        }
        else if (command == "ENEMY_BIND_EMITTER") {
            std::string tag;
            std::string emitterName;
            int enabledInt = 1;
            if (!parseRequiredString(tag, "tag") || !parseRequiredString(emitterName, "emitterName")) return;
            if (!(ss >> enabledInt)) {
                enabledInt = 1;
            }

            mEvents.push_back({sf::seconds(time), [this, tag, emitterName, enabledInt, lineNo, warn](Game& game) {
                auto emitterIt = mShotEmitterTemplates.find(emitterName);
                if (emitterIt == mShotEmitterTemplates.end()) {
                    warn(lineNo, "ENEMY_BIND_EMITTER references undefined emitter template: " + emitterName);
                    return;
                }

                Enemy::ShotEmitterConfig config = emitterIt->second.config;
                config.enabled = (enabledInt != 0);
                game.addShotEmitterByTag(tag, config);
            }});
        }
        else if (command == "ENEMY_SET_EMITTER") {
            std::string tag;
            std::string emitterName;
            int enabledInt = 1;
            if (!parseRequiredString(tag, "tag") || !parseRequiredString(emitterName, "emitterName") || !parseRequiredInt(enabledInt, "enabled")) return;

            mEvents.push_back({sf::seconds(time), [tag, emitterName, enabledInt](Game& game) {
                game.setShotEmitterEnabledByTag(tag, emitterName, enabledInt != 0);
            }});
        }
        else if (command == "ENEMY_SET_ALL_EMITTERS") {
            std::string tag;
            int enabledInt = 1;
            if (!parseRequiredString(tag, "tag") || !parseRequiredInt(enabledInt, "enabled")) return;

            mEvents.push_back({sf::seconds(time), [tag, enabledInt](Game& game) {
                game.setAllShotEmittersEnabledByTag(tag, enabledInt != 0);
            }});
        }
        else if (command == "ENEMY_FIRE_EMITTER") {
            std::string tag;
            std::string emitterName;
            float phaseAngle = 0.f;
            if (!parseRequiredString(tag, "tag") || !parseRequiredString(emitterName, "emitterName")) return;
            if (!(ss >> phaseAngle)) {
                phaseAngle = 0.f;
            }

            mEvents.push_back({sf::seconds(time), [this, tag, emitterName, phaseAngle, lineNo, warn](Game& game) {
                auto emitterIt = mShotEmitterTemplates.find(emitterName);
                if (emitterIt == mShotEmitterTemplates.end()) {
                    warn(lineNo, "ENEMY_FIRE_EMITTER references undefined emitter template: " + emitterName);
                    return;
                }

                game.fireEmitterBurstByTag(tag, emitterIt->second.config, phaseAngle);
            }});
        }
        else if (command == "ENEMY_PULSE_EMITTER") {
            std::string tag;
            std::string emitterName;
            float intervalSec = 0.3f;
            float durationSec = 1.0f;
            float phaseAngle = 0.f;
            if (!parseRequiredString(tag, "tag") || !parseRequiredString(emitterName, "emitterName") ||
                !parseRequired(intervalSec, "intervalSec") || !parseRequired(durationSec, "durationSec")) return;
            if (!(ss >> phaseAngle)) {
                phaseAngle = 0.f;
            }

            mEvents.push_back({sf::seconds(time), [this, tag, emitterName, intervalSec, durationSec, phaseAngle, lineNo, warn](Game&) {
                auto emitterIt = mShotEmitterTemplates.find(emitterName);
                if (emitterIt == mShotEmitterTemplates.end()) {
                    warn(lineNo, "ENEMY_PULSE_EMITTER references undefined emitter template: " + emitterName);
                    return;
                }

                TemplatePulseEmitter pulse;
                pulse.sourceTag = tag;
                pulse.config = emitterIt->second.config;
                pulse.phaseAngleDeg = phaseAngle;
                pulse.interval = sf::seconds(intervalSec > 0.f ? intervalSec : 0.25f);
                pulse.duration = sf::seconds(durationSec > 0.f ? durationSec : 1.f);
                pulse.elapsed = sf::Time::Zero;
                pulse.fireTimer = pulse.interval;
                mTemplatePulseEmitters.push_back(pulse);
            }});
        }
        else if (command == "ENEMY_SPAWN_PATH_PROFILE") {
            std::string templateName;
            float x = 0.f;
            float y = 0.f;
            int loopFlag = 0;
            int easeFlag = 0;
            std::string pathName;
            std::string profileName;
            float curveTension = 0.f;
            std::string tag;

            if (!parseRequiredString(templateName, "templateName") || !parseRequired(x, "x") || !parseRequired(y, "y") ||
                !parseRequiredInt(loopFlag, "loopFlag") || !parseRequiredInt(easeFlag, "easeFlag") ||
                !parseRequiredString(pathName, "pathName") || !parseRequiredString(profileName, "profileName")) return;

            if (!(ss >> curveTension)) {
                curveTension = 0.f;
            }
            if (!(ss >> tag)) {
                tag.clear();
            }

            mEvents.push_back({sf::seconds(time), [this, applyEnemyTemplate, templateName, x, y, loopFlag, easeFlag, pathName, profileName, curveTension, tag, lineNo, warn](Game& game) {
                auto enemyIt = mEnemyTemplates.find(templateName);
                if (enemyIt == mEnemyTemplates.end()) {
                    warn(lineNo, "ENEMY_SPAWN_PATH_PROFILE references undefined template: " + templateName);
                    return;
                }

                auto pathIt = mPathTemplates.find(pathName);
                if (pathIt == mPathTemplates.end() || pathIt->second.empty()) {
                    warn(lineNo, "ENEMY_SPAWN_PATH_PROFILE references undefined or empty path template: " + pathName);
                    return;
                }

                auto profileIt = mPathMotionProfiles.find(profileName);
                if (profileIt == mPathMotionProfiles.end() || profileIt->second.segmentSpeeds.empty()) {
                    warn(lineNo, "ENEMY_SPAWN_PATH_PROFILE references undefined or empty path profile: " + profileName);
                    return;
                }

                Enemy* enemy = game.spawnEnemy(enemyIt->second.type, x, y);
                if (!enemy) return;

                applyEnemyTemplate(enemy, enemyIt->second);
                if (!tag.empty()) {
                    enemy->setScriptTag(tag);
                }

                bool useEase = (easeFlag == 1);
                bool useCurve = (easeFlag == 2);
                enemy->setWaypointPathWithProfile(pathIt->second, profileIt->second.segmentSpeeds, profileIt->second.segmentHoldsSec, loopFlag != 0, useEase, useCurve, curveTension);
            }});
        }
        else if (command == "ENEMY_FORCE_RETREAT") {
            std::string tag;
            if (!parseRequiredString(tag, "tag")) return;

            mEvents.push_back({sf::seconds(time), [tag](Game& game) {
                game.forceEnemiesRetreatByTag(tag);
            }});
        }
        else if (command == "ENEMY_FORCE_ATTACK") {
            std::string tag;
            if (!parseRequiredString(tag, "tag")) return;

            mEvents.push_back({sf::seconds(time), [tag](Game& game) {
                game.forceEnemiesAttackByTag(tag);
            }});
        }
        else if (command == "ENEMY_SWITCH_PATH") {
            std::string tag;
            float pathSpeed = 160.f;
            int loopFlag = 0;
            float holdSec = 0.f;
            int easeFlag = 0;
            std::string pathName;
            float curveTension = 0.f;
            if (!parseRequiredString(tag, "tag") || !parseRequired(pathSpeed, "pathSpeed") || !parseRequiredInt(loopFlag, "loopFlag") ||
                !parseRequired(holdSec, "holdSec") || !parseRequiredInt(easeFlag, "easeFlag") || !parseRequiredString(pathName, "pathName")) return;

            if (!(ss >> curveTension)) {
                curveTension = 0.f;
            }

            mEvents.push_back({sf::seconds(time), [this, tag, pathSpeed, loopFlag, holdSec, easeFlag, pathName, curveTension, lineNo, warn](Game& game) {
                auto pathIt = mPathTemplates.find(pathName);
                if (pathIt == mPathTemplates.end() || pathIt->second.empty()) {
                    warn(lineNo, "ENEMY_SWITCH_PATH references undefined or empty path template: " + pathName);
                    return;
                }

                bool useEase = (easeFlag == 1);
                bool useCurve = (easeFlag == 2);
                game.switchEnemiesPathByTag(tag, pathIt->second, pathSpeed, loopFlag != 0, sf::seconds(std::max(0.f, holdSec)), useEase, useCurve, curveTension);
            }});
        }
        else if (command == "ENEMY_SWITCH_PATH_PROFILE") {
            std::string tag;
            int loopFlag = 0;
            int easeFlag = 0;
            std::string pathName;
            std::string profileName;
            float curveTension = 0.f;
            if (!parseRequiredString(tag, "tag") || !parseRequiredInt(loopFlag, "loopFlag") || !parseRequiredInt(easeFlag, "easeFlag") ||
                !parseRequiredString(pathName, "pathName") || !parseRequiredString(profileName, "profileName")) return;

            if (!(ss >> curveTension)) {
                curveTension = 0.f;
            }

            mEvents.push_back({sf::seconds(time), [this, tag, loopFlag, easeFlag, pathName, profileName, curveTension, lineNo, warn](Game& game) {
                auto pathIt = mPathTemplates.find(pathName);
                if (pathIt == mPathTemplates.end() || pathIt->second.empty()) {
                    warn(lineNo, "ENEMY_SWITCH_PATH_PROFILE references undefined or empty path template: " + pathName);
                    return;
                }

                auto profileIt = mPathMotionProfiles.find(profileName);
                if (profileIt == mPathMotionProfiles.end() || profileIt->second.segmentSpeeds.empty()) {
                    warn(lineNo, "ENEMY_SWITCH_PATH_PROFILE references undefined or empty path profile: " + profileName);
                    return;
                }

                bool useEase = (easeFlag == 1);
                bool useCurve = (easeFlag == 2);
                game.switchEnemiesPathProfileByTag(tag, pathIt->second, profileIt->second.segmentSpeeds, profileIt->second.segmentHoldsSec, loopFlag != 0, useEase, useCurve, curveTension);
            }});
        }
        else if (command == "ENEMY_BARRAGE_FAN") {
            warn(lineNo, "ENEMY_BARRAGE_FAN is deprecated, prefer ENEMY_FIRE_EMITTER with EMITTER_DEFINE template.");
            std::string tag;
            float targetX = 0.f;
            float targetY = 0.f;
            int count = 0;
            float spreadDeg = 0.f;
            float speed = 0.f;
            std::string styleStr = "ORB";
            int damage = 1;
            float lifetimeSec = 0.f;

            if (!parseRequiredString(tag, "tag") || !parseRequired(targetX, "targetX") || !parseRequired(targetY, "targetY") ||
                !parseRequiredInt(count, "count") || !parseRequired(spreadDeg, "spreadDeg") || !parseRequired(speed, "speed") ||
                !parseRequiredString(styleStr, "style")) return;
            if (!(ss >> damage)) {
                damage = 1;
            }
            if (!(ss >> lifetimeSec)) {
                lifetimeSec = 0.f;
            }

            Bullet::Style style = parseBulletStyle(styleStr);
            mEvents.push_back({sf::seconds(time), [tag, targetX, targetY, count, spreadDeg, speed, style, damage, lifetimeSec](Game& game) {
                game.fireFanPatternByTag(tag, sf::Vector2f(targetX, targetY), count, spreadDeg, speed, style, damage, sf::seconds(std::max(0.f, lifetimeSec)));
            }});
        }
        else if (command == "ENEMY_BARRAGE_AIMED_FAN") {
            warn(lineNo, "ENEMY_BARRAGE_AIMED_FAN is deprecated, prefer ENEMY_FIRE_EMITTER with EMITTER_DEFINE template.");
            std::string tag;
            int count = 0;
            float spreadDeg = 0.f;
            float speed = 0.f;
            std::string styleStr = "ORB";
            int damage = 1;
            float lifetimeSec = 0.f;

            if (!parseRequiredString(tag, "tag") || !parseRequiredInt(count, "count") || !parseRequired(spreadDeg, "spreadDeg") ||
                !parseRequired(speed, "speed") || !parseRequiredString(styleStr, "style")) return;
            if (!(ss >> damage)) {
                damage = 1;
            }
            if (!(ss >> lifetimeSec)) {
                lifetimeSec = 0.f;
            }

            Bullet::Style style = parseBulletStyle(styleStr);
            mEvents.push_back({sf::seconds(time), [tag, count, spreadDeg, speed, style, damage, lifetimeSec](Game& game) {
                game.fireAimedFanPatternByTag(tag, count, spreadDeg, speed, style, damage, sf::seconds(std::max(0.f, lifetimeSec)));
            }});
        }
        else if (command == "ENEMY_BARRAGE_RING") {
            warn(lineNo, "ENEMY_BARRAGE_RING is deprecated, prefer ENEMY_FIRE_EMITTER with EMITTER_DEFINE template.");
            std::string tag;
            int count = 0;
            float speed = 0.f;
            float baseAngle = 0.f;
            std::string styleStr = "RING";
            int damage = 1;
            float lifetimeSec = 0.f;

            if (!parseRequiredString(tag, "tag") || !parseRequiredInt(count, "count") || !parseRequired(speed, "speed") ||
                !parseRequired(baseAngle, "baseAngleDeg") || !parseRequiredString(styleStr, "style")) return;
            if (!(ss >> damage)) {
                damage = 1;
            }
            if (!(ss >> lifetimeSec)) {
                lifetimeSec = 0.f;
            }

            Bullet::Style style = parseBulletStyle(styleStr);
            mEvents.push_back({sf::seconds(time), [tag, count, speed, baseAngle, style, damage, lifetimeSec](Game& game) {
                game.fireRingPatternByTag(tag, count, speed, baseAngle, style, damage, sf::seconds(std::max(0.f, lifetimeSec)));
            }});
        }
        else if (command == "ENEMY_EMITTER_RING") {
            warn(lineNo, "ENEMY_EMITTER_RING is deprecated, prefer ENEMY_PULSE_EMITTER with EMITTER_DEFINE template.");
            std::string tag;
            int count = 0;
            float speed = 0.f;
            float baseAngle = 0.f;
            float angleStep = 0.f;
            float intervalSec = 0.f;
            float durationSec = 0.f;
            std::string styleStr = "RING";
            int damage = 1;
            float lifetimeSec = 0.f;

            if (!parseRequiredString(tag, "tag") || !parseRequiredInt(count, "count") || !parseRequired(speed, "speed") ||
                !parseRequired(baseAngle, "baseAngleDeg") || !parseRequired(angleStep, "angleStepDeg") ||
                !parseRequired(intervalSec, "intervalSec") || !parseRequired(durationSec, "durationSec") ||
                !parseRequiredString(styleStr, "style")) return;
            if (!(ss >> damage)) {
                damage = 1;
            }
            if (!(ss >> lifetimeSec)) {
                lifetimeSec = 0.f;
            }

            Bullet::Style style = parseBulletStyle(styleStr);
            mEvents.push_back({sf::seconds(time), [this, tag, count, speed, baseAngle, angleStep, intervalSec, durationSec, style, damage, lifetimeSec](Game&) {
                BarrageEmitter emitter;
                emitter.kind = BarrageEmitter::Kind::Ring;
                emitter.sourceTag = tag;
                emitter.count = count;
                emitter.speed = speed;
                emitter.angleDeg = baseAngle;
                emitter.angleStepDeg = angleStep;
                emitter.style = style;
                emitter.damage = damage;
                emitter.bulletLifetimeSec = std::max(0.f, lifetimeSec);
                emitter.interval = sf::seconds(intervalSec > 0.f ? intervalSec : 0.2f);
                emitter.duration = sf::seconds(durationSec > 0.f ? durationSec : 1.f);
                emitter.elapsed = sf::Time::Zero;
                emitter.fireTimer = emitter.interval;
                mEmitters.push_back(emitter);
            }});
        }
        else if (command == "ENEMY_EMITTER_AIMED_FAN") {
            warn(lineNo, "ENEMY_EMITTER_AIMED_FAN is deprecated, prefer ENEMY_PULSE_EMITTER with EMITTER_DEFINE template.");
            std::string tag;
            int count = 0;
            float spreadDeg = 0.f;
            float speed = 0.f;
            float intervalSec = 0.f;
            float durationSec = 0.f;
            std::string styleStr = "ORB";
            int damage = 1;
            float lifetimeSec = 0.f;

            if (!parseRequiredString(tag, "tag") || !parseRequiredInt(count, "count") || !parseRequired(spreadDeg, "spreadDeg") ||
                !parseRequired(speed, "speed") || !parseRequired(intervalSec, "intervalSec") || !parseRequired(durationSec, "durationSec") ||
                !parseRequiredString(styleStr, "style")) return;
            if (!(ss >> damage)) {
                damage = 1;
            }
            if (!(ss >> lifetimeSec)) {
                lifetimeSec = 0.f;
            }

            Bullet::Style style = parseBulletStyle(styleStr);
            mEvents.push_back({sf::seconds(time), [this, tag, count, spreadDeg, speed, intervalSec, durationSec, style, damage, lifetimeSec](Game&) {
                BarrageEmitter emitter;
                emitter.kind = BarrageEmitter::Kind::AimedFan;
                emitter.sourceTag = tag;
                emitter.count = count;
                emitter.spreadDeg = spreadDeg;
                emitter.speed = speed;
                emitter.style = style;
                emitter.damage = damage;
                emitter.bulletLifetimeSec = std::max(0.f, lifetimeSec);
                emitter.interval = sf::seconds(intervalSec > 0.f ? intervalSec : 0.25f);
                emitter.duration = sf::seconds(durationSec > 0.f ? durationSec : 1.f);
                emitter.elapsed = sf::Time::Zero;
                emitter.fireTimer = emitter.interval;
                mEmitters.push_back(emitter);
            }});
        }
        else if (command == "SPAWN_CUSTOM_PATH_PROFILE") {
            std::string typeStr;
            float x = 0.f, y = 0.f;
            int hp = 1;
            float moveSpeedY = 100.f;
            float waveIntervalSec = 2.f;
            int shotsPerBurst = 1;
            float burstIntervalSec = 0.2f;
            float bulletSpeed = 200.f;
            std::string patternStr = "DOWN";
            std::string styleStr = "ORB";
            int damage = 1;
            int loopFlag = 0;
            int easeFlag = 0;
            std::string pathName;
            std::string profileName;
            float curveTension = 0.f;
            float enterSec = 0.8f;
            float attackSec = 6.0f;
            float retreatSpeedY = 240.f;
            int retreatEnabled = 1;

            if (!parseRequiredString(typeStr, "type") || !parseRequired(x, "x") || !parseRequired(y, "y") ||
                !parseRequiredInt(hp, "hp") || !parseRequired(moveSpeedY, "moveSpeedY") || !parseRequired(waveIntervalSec, "waveIntervalSec") ||
                !parseRequiredInt(shotsPerBurst, "shotsPerBurst") || !parseRequired(burstIntervalSec, "burstIntervalSec") ||
                !parseRequired(bulletSpeed, "bulletSpeed") || !parseRequiredString(patternStr, "attackPattern") ||
                !parseRequiredString(styleStr, "bulletStyle") || !parseRequiredInt(damage, "damage") ||
                !parseRequiredInt(loopFlag, "loopFlag") || !parseRequiredInt(easeFlag, "easeFlag") ||
                !parseRequiredString(pathName, "pathName") || !parseRequiredString(profileName, "profileName")) return;

            if (!(ss >> curveTension)) {
                curveTension = 0.f;
            }
            if (!(ss >> enterSec)) {
                enterSec = 0.8f;
            }
            if (!(ss >> attackSec)) {
                attackSec = 6.0f;
            }
            if (!(ss >> retreatSpeedY)) {
                retreatSpeedY = 240.f;
            }
            if (!(ss >> retreatEnabled)) {
                retreatEnabled = 1;
            }

            Enemy::Type type = parseEnemyType(typeStr);
            Enemy::AttackPattern pattern = parseAttackPattern(patternStr);
            Bullet::Style style = parseBulletStyle(styleStr);

            mEvents.push_back({sf::seconds(time), [this, type, x, y, hp, moveSpeedY, waveIntervalSec, shotsPerBurst, burstIntervalSec, bulletSpeed, pattern, style, damage, loopFlag, easeFlag, pathName, profileName, curveTension, enterSec, attackSec, retreatSpeedY, retreatEnabled, lineNo, warn](Game& game) {
                auto pathIt = mPathTemplates.find(pathName);
                if (pathIt == mPathTemplates.end() || pathIt->second.empty()) {
                    warn(lineNo, "SPAWN_CUSTOM_PATH_PROFILE references undefined or empty path template: " + pathName);
                    return;
                }

                auto profileIt = mPathMotionProfiles.find(profileName);
                if (profileIt == mPathMotionProfiles.end() || profileIt->second.segmentSpeeds.empty()) {
                    warn(lineNo, "SPAWN_CUSTOM_PATH_PROFILE references undefined or empty path profile: " + profileName);
                    return;
                }

                Enemy* enemy = game.spawnEnemy(type, x, y);
                if (!enemy) return;

                Enemy::CombatConfig config;
                config.hitpoints = std::max(1, hp);
                config.moveSpeedY = moveSpeedY;
                config.waveInterval = sf::seconds(std::max(0.05f, waveIntervalSec));
                config.shotsPerBurst = std::max(1, shotsPerBurst);
                config.burstInterval = sf::seconds(std::max(0.f, burstIntervalSec));
                config.bulletSpeed = std::max(10.f, bulletSpeed);
                config.attackPattern = pattern;
                config.bulletStyle = style;
                config.shotDamage = std::max(1, damage);
                enemy->setCombatConfig(config, true);

                Enemy::StateMachineConfig smConfig;
                smConfig.enterDuration = sf::seconds(std::max(0.f, enterSec));
                smConfig.attackDuration = sf::seconds(std::max(0.01f, attackSec));
                smConfig.retreatSpeedY = std::max(60.f, retreatSpeedY);
                smConfig.enableRetreat = (retreatEnabled != 0);
                smConfig.stopDuringAttack = (std::abs(moveSpeedY) < 0.0001f);
                enemy->setStateMachineConfig(smConfig);

                bool useEase = (easeFlag == 1);
                bool useCurve = (easeFlag == 2);
                enemy->setWaypointPathWithProfile(pathIt->second, profileIt->second.segmentSpeeds, profileIt->second.segmentHoldsSec, loopFlag != 0, useEase, useCurve, curveTension);
            }});
        }
        else if (command == "SPAWN_PATH") {
            warn(lineNo, "SPAWN_PATH is legacy, prefer ENEMY_SPAWN_PATH or ENEMY_SPAWN_PATH_PROFILE.");
            std::string typeStr;
            float x = 0.f;
            float y = 0.f;
            float speed = 0.f;
            int loopFlag = 0;
            float holdSec = 0.f;
            if (!parseRequiredString(typeStr, "type") || !parseRequired(x, "x") || !parseRequired(y, "y") ||
                !parseRequired(speed, "speed") || !parseRequiredInt(loopFlag, "loopFlag") || !parseRequired(holdSec, "holdSec")) return;

            std::vector<sf::Vector2f> waypoints;
            float px = 0.f, py = 0.f;
            while (ss >> px >> py) {
                waypoints.emplace_back(px, py);
            }

            if (waypoints.empty()) {
                warn(lineNo, "SPAWN_PATH requires waypoint pairs.");
                return;
            }

            Enemy::Type type = parseEnemyType(typeStr);
            mEvents.push_back({sf::seconds(time), [type, x, y, speed, loopFlag, holdSec, waypoints](Game& game) {
                Enemy* enemy = game.spawnEnemy(type, x, y);
                if (enemy && !waypoints.empty()) {
                    enemy->setWaypointPath(waypoints, speed, loopFlag != 0, sf::seconds(std::max(0.f, holdSec)), false);
                }
            }});
        }
        else if (command == "SPAWN_PATH_USE") {
            warn(lineNo, "SPAWN_PATH_USE is legacy, prefer ENEMY_SPAWN_PATH or ENEMY_SPAWN_PATH_PROFILE.");
            std::string typeStr;
            float x = 0.f;
            float y = 0.f;
            float speed = 0.f;
            int loopFlag = 0;
            float holdSec = 0.f;
            std::string pathName;
            if (!parseRequiredString(typeStr, "type") || !parseRequired(x, "x") || !parseRequired(y, "y") ||
                !parseRequired(speed, "speed") || !parseRequiredInt(loopFlag, "loopFlag") || !parseRequired(holdSec, "holdSec") ||
                !parseRequiredString(pathName, "pathName")) return;

            Enemy::Type type = parseEnemyType(typeStr);
            mEvents.push_back({sf::seconds(time), [this, type, x, y, speed, loopFlag, holdSec, pathName, lineNo, warn](Game& game) {
                Enemy* enemy = game.spawnEnemy(type, x, y);
                auto it = mPathTemplates.find(pathName);
                if (enemy && it != mPathTemplates.end() && !it->second.empty()) {
                    enemy->setWaypointPath(it->second, speed, loopFlag != 0, sf::seconds(std::max(0.f, holdSec)), false);
                } else {
                    warn(lineNo, "SPAWN_PATH_USE references undefined or empty path template: " + pathName);
                }
            }});
        }
        else if (command == "SPAWN_PATH_EASE") {
            warn(lineNo, "SPAWN_PATH_EASE is legacy, prefer ENEMY_SPAWN_PATH with easeFlag=1.");
            std::string typeStr;
            float x = 0.f;
            float y = 0.f;
            float speed = 0.f;
            int loopFlag = 0;
            float holdSec = 0.f;
            if (!parseRequiredString(typeStr, "type") || !parseRequired(x, "x") || !parseRequired(y, "y") ||
                !parseRequired(speed, "speed") || !parseRequiredInt(loopFlag, "loopFlag") || !parseRequired(holdSec, "holdSec")) return;

            std::vector<sf::Vector2f> waypoints;
            float px = 0.f, py = 0.f;
            while (ss >> px >> py) {
                waypoints.emplace_back(px, py);
            }

            if (waypoints.empty()) {
                warn(lineNo, "SPAWN_PATH_EASE requires waypoint pairs.");
                return;
            }

            Enemy::Type type = parseEnemyType(typeStr);
            mEvents.push_back({sf::seconds(time), [type, x, y, speed, loopFlag, holdSec, waypoints](Game& game) {
                Enemy* enemy = game.spawnEnemy(type, x, y);
                if (enemy && !waypoints.empty()) {
                    enemy->setWaypointPath(waypoints, speed, loopFlag != 0, sf::seconds(std::max(0.f, holdSec)), true);
                }
            }});
        }
        else if (command == "SPAWN_PATH_EASE_USE") {
            warn(lineNo, "SPAWN_PATH_EASE_USE is legacy, prefer ENEMY_SPAWN_PATH with easeFlag=1.");
            std::string typeStr;
            float x = 0.f;
            float y = 0.f;
            float speed = 0.f;
            int loopFlag = 0;
            float holdSec = 0.f;
            std::string pathName;
            if (!parseRequiredString(typeStr, "type") || !parseRequired(x, "x") || !parseRequired(y, "y") ||
                !parseRequired(speed, "speed") || !parseRequiredInt(loopFlag, "loopFlag") || !parseRequired(holdSec, "holdSec") ||
                !parseRequiredString(pathName, "pathName")) return;

            Enemy::Type type = parseEnemyType(typeStr);
            mEvents.push_back({sf::seconds(time), [this, type, x, y, speed, loopFlag, holdSec, pathName, lineNo, warn](Game& game) {
                Enemy* enemy = game.spawnEnemy(type, x, y);
                auto it = mPathTemplates.find(pathName);
                if (enemy && it != mPathTemplates.end() && !it->second.empty()) {
                    enemy->setWaypointPath(it->second, speed, loopFlag != 0, sf::seconds(std::max(0.f, holdSec)), true);
                } else {
                    warn(lineNo, "SPAWN_PATH_EASE_USE references undefined or empty path template: " + pathName);
                }
            }});
        }
        else if (command == "SPAWN_PATH_CURVE") {
            warn(lineNo, "SPAWN_PATH_CURVE is legacy, prefer ENEMY_SPAWN_PATH with easeFlag=2.");
            std::string typeStr;
            float x = 0.f;
            float y = 0.f;
            float speed = 0.f;
            int loopFlag = 0;
            float holdSec = 0.f;
            float tension = 0.f;
            if (!parseRequiredString(typeStr, "type") || !parseRequired(x, "x") || !parseRequired(y, "y") ||
                !parseRequired(speed, "speed") || !parseRequiredInt(loopFlag, "loopFlag") || !parseRequired(holdSec, "holdSec")) return;

            if (!(ss >> tension)) {
                tension = 0.f;
            }

            std::vector<sf::Vector2f> waypoints;
            float px = 0.f, py = 0.f;
            while (ss >> px >> py) {
                waypoints.emplace_back(px, py);
            }

            if (waypoints.empty()) {
                warn(lineNo, "SPAWN_PATH_CURVE requires waypoint pairs.");
                return;
            }

            Enemy::Type type = parseEnemyType(typeStr);
            mEvents.push_back({sf::seconds(time), [type, x, y, speed, loopFlag, holdSec, tension, waypoints](Game& game) {
                Enemy* enemy = game.spawnEnemy(type, x, y);
                if (enemy && !waypoints.empty()) {
                    enemy->setWaypointPath(waypoints, speed, loopFlag != 0, sf::seconds(std::max(0.f, holdSec)), false, true, tension);
                }
            }});
        }
        else if (command == "SPAWN_PATH_CURVE_USE") {
            warn(lineNo, "SPAWN_PATH_CURVE_USE is legacy, prefer ENEMY_SPAWN_PATH with easeFlag=2.");
            std::string typeStr;
            float x = 0.f;
            float y = 0.f;
            float speed = 0.f;
            int loopFlag = 0;
            float holdSec = 0.f;
            std::string pathName;
            float tension = 0.f;
            if (!parseRequiredString(typeStr, "type") || !parseRequired(x, "x") || !parseRequired(y, "y") ||
                !parseRequired(speed, "speed") || !parseRequiredInt(loopFlag, "loopFlag") || !parseRequired(holdSec, "holdSec") ||
                !parseRequiredString(pathName, "pathName")) return;

            if (!(ss >> tension)) {
                tension = 0.f;
            }

            Enemy::Type type = parseEnemyType(typeStr);
            mEvents.push_back({sf::seconds(time), [this, type, x, y, speed, loopFlag, holdSec, pathName, tension, lineNo, warn](Game& game) {
                Enemy* enemy = game.spawnEnemy(type, x, y);
                auto it = mPathTemplates.find(pathName);
                if (enemy && it != mPathTemplates.end() && !it->second.empty()) {
                    enemy->setWaypointPath(it->second, speed, loopFlag != 0, sf::seconds(std::max(0.f, holdSec)), false, true, tension);
                } else {
                    warn(lineNo, "SPAWN_PATH_CURVE_USE references undefined or empty path template: " + pathName);
                }
            }});
        }
        else if (command == "SPAWN_LINE") {
            warn(lineNo, "SPAWN_LINE is deprecated, prefer ENEMY_DEFINE + ENEMY_SPAWN_LINE.");
            std::string typeStr;
            int count = 0;
            float startX = 0.f;
            float startY = 0.f;
            float stepX = 0.f;
            float stepY = 0.f;
            if (!parseRequiredString(typeStr, "type") || !parseRequiredInt(count, "count") || !parseRequired(startX, "startX") ||
                !parseRequired(startY, "startY") || !parseRequired(stepX, "stepX") || !parseRequired(stepY, "stepY")) return;

            Enemy::Type type = parseEnemyType(typeStr);
            if (count <= 0) {
                warn(lineNo, "SPAWN_LINE requires count > 0");
                return;
            }

            for (int i = 0; i < count; ++i) {
                float x = startX + stepX * static_cast<float>(i);
                float y = startY + stepY * static_cast<float>(i);
                mEvents.push_back({sf::seconds(time), [type, x, y](Game& game) {
                    game.spawnEnemy(type, x, y);
                }});
            }
        }
        else if (command == "BARRAGE_FAN") {
            warn(lineNo, "BARRAGE_FAN spawns bullets without enemy source, prefer ENEMY_BARRAGE_FAN.");
            float x = 0.f;
            float y = 0.f;
            float targetX = 0.f;
            float targetY = 0.f;
            int count = 0;
            float spreadDeg = 0.f;
            float speed = 0.f;
            std::string styleStr = "ORB";
            int damage = 1;
            float lifetimeSec = 0.f;
            ss >> x >> y >> targetX >> targetY >> count >> spreadDeg >> speed >> styleStr;
            if (!(ss >> damage)) {
                damage = 1;
            }
            if (!(ss >> lifetimeSec)) {
                lifetimeSec = 0.f;
            }

            Bullet::Style style = parseBulletStyle(styleStr);
            mEvents.push_back({sf::seconds(time), [x, y, targetX, targetY, count, spreadDeg, speed, style, damage, lifetimeSec](Game& game) {
                game.fireFanPattern(sf::Vector2f(x, y), sf::Vector2f(targetX, targetY), count, spreadDeg, speed, style, damage, sf::seconds(std::max(0.f, lifetimeSec)));
            }});
        }
        else if (command == "BARRAGE_AIMED_FAN") {
            warn(lineNo, "BARRAGE_AIMED_FAN spawns bullets without enemy source, prefer ENEMY_BARRAGE_AIMED_FAN.");
            float x = 0.f;
            float y = 0.f;
            int count = 0;
            float spreadDeg = 0.f;
            float speed = 0.f;
            std::string styleStr = "ORB";
            int damage = 1;
            float lifetimeSec = 0.f;
            ss >> x >> y >> count >> spreadDeg >> speed >> styleStr;
            if (!(ss >> damage)) {
                damage = 1;
            }
            if (!(ss >> lifetimeSec)) {
                lifetimeSec = 0.f;
            }

            Bullet::Style style = parseBulletStyle(styleStr);
            mEvents.push_back({sf::seconds(time), [x, y, count, spreadDeg, speed, style, damage, lifetimeSec](Game& game) {
                game.fireFanPattern(sf::Vector2f(x, y), game.getPlayerPosition(), count, spreadDeg, speed, style, damage, sf::seconds(std::max(0.f, lifetimeSec)));
            }});
        }
        else if (command == "BARRAGE_RING") {
            warn(lineNo, "BARRAGE_RING spawns bullets without enemy source, prefer ENEMY_BARRAGE_RING.");
            float x = 0.f;
            float y = 0.f;
            int count = 0;
            float speed = 0.f;
            float baseAngle = 0.f;
            std::string styleStr = "RING";
            int damage = 1;
            float lifetimeSec = 0.f;
            ss >> x >> y >> count >> speed >> baseAngle >> styleStr;
            if (!(ss >> damage)) {
                damage = 1;
            }
            if (!(ss >> lifetimeSec)) {
                lifetimeSec = 0.f;
            }

            Bullet::Style style = parseBulletStyle(styleStr);
            mEvents.push_back({sf::seconds(time), [x, y, count, speed, baseAngle, style, damage, lifetimeSec](Game& game) {
                game.fireRingPattern(sf::Vector2f(x, y), count, speed, baseAngle, style, damage, sf::seconds(std::max(0.f, lifetimeSec)));
            }});
        }
        else if (command == "EMITTER_RING") {
            warn(lineNo, "EMITTER_RING spawns bullets without enemy source, prefer ENEMY_EMITTER_RING.");
            float x = 0.f;
            float y = 0.f;
            int count = 0;
            float speed = 0.f;
            float baseAngle = 0.f;
            float angleStep = 0.f;
            float intervalSec = 0.f;
            float durationSec = 0.f;
            std::string styleStr = "RING";
            int damage = 1;
            float lifetimeSec = 0.f;
            ss >> x >> y >> count >> speed >> baseAngle >> angleStep >> intervalSec >> durationSec >> styleStr;
            if (!(ss >> damage)) {
                damage = 1;
            }
            if (!(ss >> lifetimeSec)) {
                lifetimeSec = 0.f;
            }

            Bullet::Style style = parseBulletStyle(styleStr);
            mEvents.push_back({sf::seconds(time), [this, x, y, count, speed, baseAngle, angleStep, intervalSec, durationSec, style, damage, lifetimeSec](Game&) {
                BarrageEmitter emitter;
                emitter.kind = BarrageEmitter::Kind::Ring;
                emitter.origin = sf::Vector2f(x, y);
                emitter.count = count;
                emitter.speed = speed;
                emitter.angleDeg = baseAngle;
                emitter.angleStepDeg = angleStep;
                emitter.style = style;
                emitter.damage = damage;
                emitter.bulletLifetimeSec = std::max(0.f, lifetimeSec);
                emitter.interval = sf::seconds(intervalSec > 0.f ? intervalSec : 0.2f);
                emitter.duration = sf::seconds(durationSec > 0.f ? durationSec : 1.f);
                emitter.elapsed = sf::Time::Zero;
                emitter.fireTimer = emitter.interval;
                mEmitters.push_back(emitter);
            }});
        }
        else if (command == "EMITTER_AIMED_FAN") {
            warn(lineNo, "EMITTER_AIMED_FAN spawns bullets without enemy source, prefer ENEMY_EMITTER_AIMED_FAN.");
            float x = 0.f;
            float y = 0.f;
            int count = 0;
            float spreadDeg = 0.f;
            float speed = 0.f;
            float intervalSec = 0.f;
            float durationSec = 0.f;
            std::string styleStr = "ORB";
            int damage = 1;
            float lifetimeSec = 0.f;
            ss >> x >> y >> count >> spreadDeg >> speed >> intervalSec >> durationSec >> styleStr;
            if (!(ss >> damage)) {
                damage = 1;
            }
            if (!(ss >> lifetimeSec)) {
                lifetimeSec = 0.f;
            }

            Bullet::Style style = parseBulletStyle(styleStr);
            mEvents.push_back({sf::seconds(time), [this, x, y, count, spreadDeg, speed, intervalSec, durationSec, style, damage, lifetimeSec](Game&) {
                BarrageEmitter emitter;
                emitter.kind = BarrageEmitter::Kind::AimedFan;
                emitter.origin = sf::Vector2f(x, y);
                emitter.count = count;
                emitter.spreadDeg = spreadDeg;
                emitter.speed = speed;
                emitter.style = style;
                emitter.damage = damage;
                emitter.bulletLifetimeSec = std::max(0.f, lifetimeSec);
                emitter.interval = sf::seconds(intervalSec > 0.f ? intervalSec : 0.25f);
                emitter.duration = sf::seconds(durationSec > 0.f ? durationSec : 1.f);
                emitter.elapsed = sf::Time::Zero;
                emitter.fireTimer = emitter.interval;
                mEmitters.push_back(emitter);
            }});
        }
        else if (command == "BOSS") {
            int bossId = 1;
            if (!parseRequiredInt(bossId, "bossId")) return;

            mEvents.push_back({sf::seconds(time), [bossId](Game& game) {
                auto boss = Boss::create(bossId, 300.f, -100.f);
                game.spawnBoss(std::move(boss));
            }});
        }
        else {
            warn(lineNo, "Unknown command: " + command);
        }
    };

    while (std::getline(file, line)) {
        ++lineNumber;
        trim(line);
        if (line.empty() || line[0] == '#') continue;

        std::stringstream lineStream(line);
        std::string firstToken;
        lineStream >> firstToken;
        if (firstToken.empty()) continue;

        if (firstToken == "TIME") {
            float absoluteTime = timelineCursor;
            if (lineStream >> absoluteTime) {
                timelineCursor = absoluteTime;
            } else {
                warn(lineNumber, "TIME requires one float argument.");
            }
            continue;
        }

        if (firstToken == "WAIT") {
            float delta = 0.f;
            if (lineStream >> delta) {
                timelineCursor += std::max(0.f, delta);
            } else {
                warn(lineNumber, "WAIT requires one float argument.");
            }
            continue;
        }

        float eventTime = timelineCursor;
        std::string command;

        if (firstToken == "AT") {
            float absoluteTime = timelineCursor;
            if (!(lineStream >> absoluteTime >> command)) {
                warn(lineNumber, "AT syntax requires: AT <time> <COMMAND> ...");
                continue;
            }
            eventTime = absoluteTime;
        } else if (!firstToken.empty() && firstToken[0] == '+') {
            float delta = 0.f;
            if (!tryParseFloat(firstToken.substr(1), delta)) {
                warn(lineNumber, "Invalid relative time token: " + firstToken);
                continue;
            }
            timelineCursor += std::max(0.f, delta);
            eventTime = timelineCursor;
            if (!(lineStream >> command)) {
                warn(lineNumber, "Relative time syntax requires command after +dt token.");
                continue;
            }
        } else {
            float absoluteTime = 0.f;
            if (tryParseFloat(firstToken, absoluteTime)) {
                eventTime = absoluteTime;
                if (!(lineStream >> command)) {
                    warn(lineNumber, "Absolute time syntax requires command after time value.");
                    continue;
                }
            } else {
                command = firstToken;
                eventTime = timelineCursor;
            }
        }

        timelineCursor = std::max(timelineCursor, eventTime);
        parseAndPushCommand(eventTime, lineNumber, command, lineStream);
    }
}
