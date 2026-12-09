#pragma once
#include <string>
#include "logging/ILogger.h"

class Building {
protected:
    int id_;
    std::string type_;
    int health_;
    int maxHealth_;
    int x_, y_;
    int buildProgress_;
    char symbol_;
    std::shared_ptr<ILogger> logger_;

public:
    Building(int id, std::string type, int hp, char sym, int x, int y, std::shared_ptr<ILogger> logger);
    virtual ~Building() = default;

    virtual void update();
    virtual void produce();

    int getId() const { return id_; }
    std::string getType() const { return type_; }
    int getHealth() const { return health_; }
    int getX() const { return x_; }
    int getY() const { return y_; }
    int getBuildProgress() const { return buildProgress_; }
    bool isCompleted() const { return buildProgress_ >= 100; }
    char getSymbol() const { return symbol_; }
    virtual std::string getGlyph() const { return "H"; }

    void setHealth(int hp) { health_ = hp; }
    void setBuildProgress(int prog) { buildProgress_ = prog; }
    void setId(int id) { id_ = id; }
};