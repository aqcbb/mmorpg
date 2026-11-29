#include "command/commands/EndTurnCommand.h"
#include "mediator/GameMediator.h"

void EndTurnCommand::execute() {
    if (auto med = mediator_.lock()) {
        med->endTurn();
    }
}