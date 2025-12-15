#pragma once
#include <SFML/System.hpp>
#include <vector>
#include <string>
#include <functional>

// Forward declaration
class Game;

struct LevelEvent {
    sf::Time time;
    std::function<void(Game&)> action;
    bool executed = false;
};

class LevelManager {
public:
    LevelManager(Game& game);
    
    void loadLevel(int levelNumber);
    void update(sf::Time deltaTime);
    void reset();

private:
    Game& mGame;
    std::vector<LevelEvent> mEvents;
    sf::Time mCurrentTime;
    int mCurrentEventIndex;
    
    void loadLevelFromFile(const std::string& filename);
    void createBoss(int bossId);
};
