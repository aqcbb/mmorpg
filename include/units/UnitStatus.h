#pragma once
#include <string>

enum class StatusEffect {
	None,
	Poisoned,
	Stunned
};

struct UnitStatus {
	StatusEffect type = StatusEffect::None;
	int duration = 0;
	int damagePerTurn = 0;
};