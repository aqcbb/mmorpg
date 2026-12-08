#include "command/commands/MoveUnitCommand.h"
#include "mediator/GameMediator.h"
#include "manager/UnitManager.h"
#include "units/Unit.h"

void MoveUnitCommand::execute() {
    if (auto m = mediator_.lock()) {
        if (auto u = m->getUnitManager()->getUnitById(unitId_)) {
            oldX_ = u->getPosition().x;
            oldY_ = u->getPosition().y;
            m->moveUnit(unitId_, x_, y_);
            if (u->getPosition().x != oldX_ || u->getPosition().y != oldY_) {
                executed_ = true;
            }
        }
    }
}

bool MoveUnitCommand::undo() {
    if (!executed_ || oldX_ < 0 || oldY_ < 0) return false;
    if (auto m = mediator_.lock()) {
        if (auto u = m->getUnitManager()->getUnitById(unitId_)) {
            u->setPosition(Point{ oldX_, oldY_ });
            u->setMoved(false);
            if (auto logger = m->getLogger()) {
                logger->log(LogEvent("INFO", "COMMAND",
                    "Undo move: Unit " + std::to_string(unitId_) + " returned to (" +
                    std::to_string(oldX_) + "," + std::to_string(oldY_) + ")"));
            }
            executed_ = false;
            return true;
        }
    }
    return false;
}