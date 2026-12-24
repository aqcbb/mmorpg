#pragma once
#include <stdexcept>

/**
 * @brief Атрибут маны с жёсткими инвариантами (согласован с Health):
 * - maxMp >= 0
 * - 0 <= mp <= maxMp
 * Конструкторы отклоняют некорректную инициализацию через std::invalid_argument.
 */
class Mana {
private:
	int mp;
	int maxMp;
public:
	Mana(int max) : mp(max), maxMp(max) {
		if (max < 0) {
			throw std::invalid_argument("Max MP cannot be negative");
		}
	}

	Mana(int current, int max) : mp(current), maxMp(max) {
		if (max < 0) {
			throw std::invalid_argument("Max MP cannot be negative");
		}
		if (current < 0 || current > max) {
			throw std::invalid_argument("Current MP must be within [0, maxMp]");
		}
	}

	void decrease(int amount) {
		if (amount < 0) {
			throw std::invalid_argument("Decrease amount cannot be negative");
		}
		mp -= amount;
		if (mp < 0) mp = 0;
	}

	void increase(int amount) {
		if (amount < 0) {
			throw std::invalid_argument("Increase amount cannot be negative");
		}
		mp += amount;
		if (mp > maxMp) mp = maxMp;
	}

	bool isZero() const { return mp == 0; }
	int getValue() const { return mp; }
	int getMax() const { return maxMp; }
};