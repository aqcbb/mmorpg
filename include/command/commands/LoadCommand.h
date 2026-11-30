#pragma once
#include "command/Command.h"
#include <string>

class LoadCommand : public Command {
private:
    std::string filename_;
public:
    LoadCommand(std::weak_ptr<GameMediator> m, const std::string& filename)
        : Command(m), filename_(filename) {
    }
    void execute() override;
};
