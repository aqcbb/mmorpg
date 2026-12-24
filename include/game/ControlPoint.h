#pragma once

#include "core/Position.h"

class ControlPoint {
private:
    Point position_;
    bool captured_ = false;

public:
    explicit ControlPoint(const Point& position)
        : position_(position) {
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
};