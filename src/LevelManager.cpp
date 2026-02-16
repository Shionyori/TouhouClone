#include "LevelManager.h"
#include "Game.h"
#include "Boss.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <string>

LevelManager::LevelManager(Game& game)
: mGame(game)
, mCurrentTime(sf::Time::Zero)
, mCurrentEventIndex(0)
{
}

void LevelManager::loadLevel(int levelNumber) {
    mEvents.clear();
    mEmitters.clear();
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
                mGame.fireRingPattern(emitter.origin, emitter.count, emitter.speed, emitter.angleDeg, emitter.style, emitter.damage);
                emitter.angleDeg += emitter.angleStepDeg;
            } else if (emitter.kind == BarrageEmitter::Kind::AimedFan) {
                mGame.fireFanPattern(emitter.origin, mGame.getPlayerPosition(), emitter.count, emitter.spreadDeg, emitter.speed, emitter.style, emitter.damage);
            }

            emitter.fireTimer -= emitter.interval;
        }
    }

    mEmitters.erase(
        std::remove_if(mEmitters.begin(), mEmitters.end(), [](const BarrageEmitter& emitter) {
            return emitter.elapsed > emitter.duration;
        }),
        mEmitters.end()
    );
}

void LevelManager::reset() {
    mCurrentTime = sf::Time::Zero;
    mCurrentEventIndex = 0;
    mEmitters.clear();
    for (auto& event : mEvents) {
        event.executed = false;
    }
}

void LevelManager::loadLevelFromFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Failed to load level file: " << filename << std::endl;
        return;
    }

    std::string line;
    float timelineCursor = 0.f;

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

    auto parseAndPushCommand = [this, &parseEnemyType, &parseBulletStyle](float time, const std::string& command, std::stringstream& ss) {
        if (command == "SPAWN") {
            std::string typeStr;
            float x = 0.f, y = 0.f;
            ss >> typeStr >> x >> y;

            Enemy::Type type = parseEnemyType(typeStr);

            mEvents.push_back({sf::seconds(time), [type, x, y](Game& game) {
                game.spawnEnemy(type, x, y);
            }});
        }
        else if (command == "SPAWN_LINE") {
            std::string typeStr;
            int count = 0;
            float startX = 0.f;
            float startY = 0.f;
            float stepX = 0.f;
            float stepY = 0.f;
            ss >> typeStr >> count >> startX >> startY >> stepX >> stepY;

            Enemy::Type type = parseEnemyType(typeStr);
            if (count <= 0) return;

            for (int i = 0; i < count; ++i) {
                float x = startX + stepX * static_cast<float>(i);
                float y = startY + stepY * static_cast<float>(i);
                mEvents.push_back({sf::seconds(time), [type, x, y](Game& game) {
                    game.spawnEnemy(type, x, y);
                }});
            }
        }
        else if (command == "BARRAGE_FAN") {
            float x = 0.f;
            float y = 0.f;
            float targetX = 0.f;
            float targetY = 0.f;
            int count = 0;
            float spreadDeg = 0.f;
            float speed = 0.f;
            std::string styleStr = "ORB";
            int damage = 1;
            ss >> x >> y >> targetX >> targetY >> count >> spreadDeg >> speed >> styleStr;
            if (!(ss >> damage)) {
                damage = 1;
            }

            Bullet::Style style = parseBulletStyle(styleStr);
            mEvents.push_back({sf::seconds(time), [x, y, targetX, targetY, count, spreadDeg, speed, style, damage](Game& game) {
                game.fireFanPattern(sf::Vector2f(x, y), sf::Vector2f(targetX, targetY), count, spreadDeg, speed, style, damage);
            }});
        }
        else if (command == "BARRAGE_AIMED_FAN") {
            float x = 0.f;
            float y = 0.f;
            int count = 0;
            float spreadDeg = 0.f;
            float speed = 0.f;
            std::string styleStr = "ORB";
            int damage = 1;
            ss >> x >> y >> count >> spreadDeg >> speed >> styleStr;
            if (!(ss >> damage)) {
                damage = 1;
            }

            Bullet::Style style = parseBulletStyle(styleStr);
            mEvents.push_back({sf::seconds(time), [x, y, count, spreadDeg, speed, style, damage](Game& game) {
                game.fireFanPattern(sf::Vector2f(x, y), game.getPlayerPosition(), count, spreadDeg, speed, style, damage);
            }});
        }
        else if (command == "BARRAGE_RING") {
            float x = 0.f;
            float y = 0.f;
            int count = 0;
            float speed = 0.f;
            float baseAngle = 0.f;
            std::string styleStr = "RING";
            int damage = 1;
            ss >> x >> y >> count >> speed >> baseAngle >> styleStr;
            if (!(ss >> damage)) {
                damage = 1;
            }

            Bullet::Style style = parseBulletStyle(styleStr);
            mEvents.push_back({sf::seconds(time), [x, y, count, speed, baseAngle, style, damage](Game& game) {
                game.fireRingPattern(sf::Vector2f(x, y), count, speed, baseAngle, style, damage);
            }});
        }
        else if (command == "EMITTER_RING") {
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
            ss >> x >> y >> count >> speed >> baseAngle >> angleStep >> intervalSec >> durationSec >> styleStr;
            if (!(ss >> damage)) {
                damage = 1;
            }

            Bullet::Style style = parseBulletStyle(styleStr);
            mEvents.push_back({sf::seconds(time), [this, x, y, count, speed, baseAngle, angleStep, intervalSec, durationSec, style, damage](Game&) {
                BarrageEmitter emitter;
                emitter.kind = BarrageEmitter::Kind::Ring;
                emitter.origin = sf::Vector2f(x, y);
                emitter.count = count;
                emitter.speed = speed;
                emitter.angleDeg = baseAngle;
                emitter.angleStepDeg = angleStep;
                emitter.style = style;
                emitter.damage = damage;
                emitter.interval = sf::seconds(intervalSec > 0.f ? intervalSec : 0.2f);
                emitter.duration = sf::seconds(durationSec > 0.f ? durationSec : 1.f);
                emitter.elapsed = sf::Time::Zero;
                emitter.fireTimer = emitter.interval;
                mEmitters.push_back(emitter);
            }});
        }
        else if (command == "EMITTER_AIMED_FAN") {
            float x = 0.f;
            float y = 0.f;
            int count = 0;
            float spreadDeg = 0.f;
            float speed = 0.f;
            float intervalSec = 0.f;
            float durationSec = 0.f;
            std::string styleStr = "ORB";
            int damage = 1;
            ss >> x >> y >> count >> spreadDeg >> speed >> intervalSec >> durationSec >> styleStr;
            if (!(ss >> damage)) {
                damage = 1;
            }

            Bullet::Style style = parseBulletStyle(styleStr);
            mEvents.push_back({sf::seconds(time), [this, x, y, count, spreadDeg, speed, intervalSec, durationSec, style, damage](Game&) {
                BarrageEmitter emitter;
                emitter.kind = BarrageEmitter::Kind::AimedFan;
                emitter.origin = sf::Vector2f(x, y);
                emitter.count = count;
                emitter.spreadDeg = spreadDeg;
                emitter.speed = speed;
                emitter.style = style;
                emitter.damage = damage;
                emitter.interval = sf::seconds(intervalSec > 0.f ? intervalSec : 0.25f);
                emitter.duration = sf::seconds(durationSec > 0.f ? durationSec : 1.f);
                emitter.elapsed = sf::Time::Zero;
                emitter.fireTimer = emitter.interval;
                mEmitters.push_back(emitter);
            }});
        }
        else if (command == "BOSS") {
            int bossId = 1;
            ss >> bossId;

            mEvents.push_back({sf::seconds(time), [bossId](Game& game) {
                auto boss = Boss::create(bossId, 300.f, -100.f);
                game.spawnBoss(std::move(boss));
            }});
        }
    };

    while (std::getline(file, line)) {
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
            }
            continue;
        }

        if (firstToken == "WAIT") {
            float delta = 0.f;
            if (lineStream >> delta) {
                timelineCursor += std::max(0.f, delta);
            }
            continue;
        }

        float eventTime = timelineCursor;
        std::string command;

        if (firstToken == "AT") {
            float absoluteTime = timelineCursor;
            if (!(lineStream >> absoluteTime >> command)) {
                continue;
            }
            eventTime = absoluteTime;
        } else if (!firstToken.empty() && firstToken[0] == '+') {
            float delta = 0.f;
            if (!tryParseFloat(firstToken.substr(1), delta)) {
                continue;
            }
            timelineCursor += std::max(0.f, delta);
            eventTime = timelineCursor;
            if (!(lineStream >> command)) {
                continue;
            }
        } else {
            float absoluteTime = 0.f;
            if (tryParseFloat(firstToken, absoluteTime)) {
                eventTime = absoluteTime;
                if (!(lineStream >> command)) {
                    continue;
                }
            } else {
                command = firstToken;
                eventTime = timelineCursor;
            }
        }

        timelineCursor = std::max(timelineCursor, eventTime);
        parseAndPushCommand(eventTime, command, lineStream);
    }
}
