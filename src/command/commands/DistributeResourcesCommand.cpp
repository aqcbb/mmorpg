#include "command/commands/DistributeResourcesCommand.h"
#include "mediator/GameMediator.h"
#include "resource/ResourceSystem.h"
#include "base/Base.h"

void DistributeResourcesCommand::execute() {
    if (auto m = mediator_.lock()) {
        auto base = m->getBase();
        if (!base) return;
        prevWood_ = base->getResources().getWood();
        prevMetal_ = base->getResources().getMetal();
        prevEnergy_ = base->getResources().getEnergy();

        m->distributeResources(from_, to_, amount_);

        if (base->getResources().getWood() != prevWood_ ||
            base->getResources().getMetal() != prevMetal_ ||
            base->getResources().getEnergy() != prevEnergy_) {
            executed_ = true;
        }
    }
}

bool DistributeResourcesCommand::undo() {
    if (!executed_) return false;
    if (auto m = mediator_.lock()) {
        if (auto base = m->getBase()) {
            base->setResources(Resources(prevWood_, prevMetal_, prevEnergy_));
            if (auto logger = m->getLogger()) {
                logger->log(LogEvent("INFO", "COMMAND", "Undo resource distribution"));
            }
            executed_ = false;
            return true;
        }
    }
    return false;
}