#pragma once
#include <stdexcept>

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
		if (hp > maxHp) hp = maxHp;
		if (hp < 0) hp = 0;
	}

	void decrease(int amount) {
		hp -= amount;
		if (hp < 0) hp = 0;
	}

	void increase(int amount) {
		hp += amount;
		if (hp > maxHp) hp = maxHp;
	}

	bool isZero() const { return hp == 0; }
	int getValue() const { return hp; }
	int getMax() const { return maxHp; }
};