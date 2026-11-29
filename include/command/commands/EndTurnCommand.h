#pragma once
#include "command/Command.h"

class EndTurnCommand : public Command {
public:
    explicit EndTurnCommand(std::weak_ptr<GameMediator> m) : Command(m) {}
    void execute() override;
};