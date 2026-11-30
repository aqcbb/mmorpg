#include "command/commands/SaveCommand.h"
#include "mediator/GameMediator.h"

void SaveCommand::execute() {
    if (auto med = mediator_.lock()) {
        med->saveGame(filename_);
    }
}