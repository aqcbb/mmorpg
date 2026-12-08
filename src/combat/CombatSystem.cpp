#include "combat/CombatSystem.h"
#include "units/Unit.h"
#include <algorithm>

int CombatSystem::calculateDamage(Unit& attacker, Unit& target) {
    return std::max(1, attacker.getDamageValue());
}

int CombatSystem::resolveCombat(Unit& attacker, Unit& target, double terrainDefenseBonus) {
    int baseDmg = calculateDamage(attacker, target);
    int modifiedDmg = (std::max)(1, static_cast<int>(std::round(baseDmg * (1.0 - terrainDefenseBonus))));
    int actualDmg = target.takeDamage(modifiedDmg);

    if (logger_) {
        std::string bonusMsg = (terrainDefenseBonus > 0.0)
            ? " (terrain cover -" + std::to_string(static_cast<int>(terrainDefenseBonus * 100)) + "%)"
            : "";
        logger_->log(LogEvent("INFO", "COMBAT",
            "Unit " + std::to_string(attacker.getId()) + " deals " + std::to_string(actualDmg) + " damage" + bonusMsg));
    }
    return actualDmg;
}