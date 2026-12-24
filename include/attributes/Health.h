#pragma once
#include <stdexcept>

/**
 * @brief Атрибут здоровья с жёсткими инвариантами:
 * - maxHp > 0
 * - 0 <= hp <= maxHp
 * Конструкторы отклоняют некорректную инициализацию через std::invalid_argument.
 * Методы decrease/increase в процессе боя ограничивают значение диапазоном [0, maxHp].
 */
class Health {
private:
	int hp;
	int maxHp;
public:
	Health(int max) : hp(max), maxHp(max) {
		if (max <= 0) throw std::invalid_argument("Max HP must be positive");
	}

	Health(int current, int max) : hp(current), maxHp(max) {
		if (max <= 0) throw std::invalid_argument("Max HP must be positive");
		if (current < 0 || current > max) {
			throw std::invalid_argument("Current HP must be within [0, maxHp]");
		}
	}

	void decrease(int amount) {
		if (amount < 0) {
			throw std::invalid_argument("Decrease amount cannot be negative");
		}
		hp -= amount;
		if (hp < 0) hp = 0;
	}

	void increase(int amount) {
		if (amount < 0) {
			throw std::invalid_argument("Increase amount cannot be negative");
		}
		hp += amount;
		if (hp > maxHp) hp = maxHp;
	}


	bool isZero() const { return hp == 0; }
	int getValue() const { return hp; }
	int getMax() const { return maxHp; }
};