#include "combat/CombatSystem.h"
#include "units/Unit.h"
#include <algorithm>

int CombatSystem::calculateDamage(Unit& attacker, Unit& target) {
    return std::max(1, attacker.getDamageValue());
}

void CombatSystem::resolveCombat(Unit& attacker, Unit& target) {
    int dmg = calculateDamage(attacker, target);
    int actualDmg = target.takeDamage(dmg);
    if (logger_) {
        logger_->log(LogEvent("INFO", "COMBAT", "Unit " + std::to_string(attacker.getId()) + " deals " + std::to_string(actualDmg) + " damage"));
    }
}
