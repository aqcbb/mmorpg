#pragma once

#include "core/Position.h"

class ControlPoint {
private:
    Point position_;
    bool captured_ = false;
    int guardId_ = -1;

public:
    explicit ControlPoint(const Point& position, int guardId = -1)
        : position_(position), guardId_(guardId) {
    }

    const Point& getPosition() const {
        return position_;
    }

    bool isCaptured() const {
        return captured_;
    }

    void capture() {
        captured_ = true;
    }

    int getGuardId() const {
        return guardId_;
    }

    void setGuardId(int id) {
        guardId_ = id;
    }
};