#include "command/commands/LoadCommand.h"
#include "mediator/GameMediator.h"

void LoadCommand::execute() {
    if (auto med = mediator_.lock()) {
        med->loadGame(filename_);
    }
}