#pragma once
#include "handler/Handler.h"

class GameFacade;

class UndoHandler : public Handler {
private:
    std::weak_ptr<GameFacade> facade_;
public:
    explicit UndoHandler(std::weak_ptr<GameFacade> facade) : facade_(std::move(facade)) {}
    bool handle(const std::string& cmd) override;
};