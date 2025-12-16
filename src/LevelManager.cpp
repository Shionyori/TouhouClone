#include "LevelManager.h"
#include "Game.h"
#include "Boss.h"
#include <iostream>
#include <fstream>
#include <sstream>

LevelManager::LevelManager(Game& game)
: mGame(game)
, mCurrentTime(sf::Time::Zero)
, mCurrentEventIndex(0)
{
}

void LevelManager::loadLevel(int levelNumber) {
    mEvents.clear();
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
}

void LevelManager::reset() {
    mCurrentTime = sf::Time::Zero;
    mCurrentEventIndex = 0;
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
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;

        std::stringstream ss(line);
        float time;
        std::string command;
        ss >> time >> command;

        if (command == "SPAWN") {
            std::string typeStr;
            float x, y;
            ss >> typeStr >> x >> y;
            
            Enemy::Type type = Enemy::Basic;
            if (typeStr == "BASIC") type = Enemy::Basic;
            else if (typeStr == "SNIPER") type = Enemy::Sniper;
            else if (typeStr == "TANK") type = Enemy::Tank;
            else if (typeStr == "ELITE") type = Enemy::Elite;

            mEvents.push_back({sf::seconds(time), [type, x, y](Game& game) {
                game.spawnEnemy(type, x, y);
            }});
        }
        else if (command == "BOSS") {
            int bossId;
            ss >> bossId;
            
            mEvents.push_back({sf::seconds(time), [bossId](Game& game) {
                auto boss = Boss::create(bossId, 300.f, -100.f);
                game.spawnBoss(std::move(boss));
            }});
        }
    }
}
