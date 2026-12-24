#pragma once

#include "observer/IObserver.h"
#include "core/Resources.h"
#include "units/UnitType.h"
#include "logging/ILogger.h"
#include <memory>
#include <vector>
#include <ostream>
#include <stdexcept>
#include <cmath>

class Unit;
class Building;

/**
 * @brief Игровая база. Наследует enable_shared_from_this для подписки на события юнитов (IObserver).
 *
 * Разделение интерфейса изменения состояния:
 * 1. Игровые операции (createUnit, removeUnit, addResources, spendResources, addBuilding) —
 *    соблюдают игровые ограничения (лимит maxUnits_, достаточность ресурсов, подписку на события).
 * 2. Методы инициализации правил и восстановления снимка Memento (setHealth, setMaxUnits,
 *    setDefenseLevel, setResources, clearUnits, createUnitWithId, syncNextIds) —
 *    используются при настройке сценария (IGameRules::setup) и загрузке сохранения (GameFacade::restore)
 *    с валидацией базовых инвариантов (health_ >= 0, maxUnits_ >= units_.size()).
 */
class Base : public IObserver, public std::enable_shared_from_this<Base> {
private:
	int health_;
	int maxUnits_;
	int defenseLevel_;
	Resources resources_;
	int nextUnitId_;
	int nextBuildingId_;
	std::vector<std::shared_ptr<Unit>> units_;
	std::vector<std::shared_ptr<Building>> buildings_;
	std::shared_ptr<ILogger> logger_;
	int x_ = 2;
	int y_ = 2;
	int radius_ = 1;
public:
	Base(int health, int maxUnits, int defenseLevel, std::shared_ptr<ILogger> logger);
	~Base() override = default;

	void onUnitEvent(const UnitEvent& event) override;

	// --- Игровые операции ---
	std::shared_ptr<Unit> createUnit(UnitType type, int x, int y);
	void removeUnit(int unitId);

	void addBuilding(std::shared_ptr<Building> building);
	std::shared_ptr<Building> getBuildingById(int id) const;

	void addResources(const Resources& res);
	bool spendResources(const Resources& cost);
	Resources getResources() const { return resources_; }

	// --- Геттеры ---
	int getHealth() const { return health_; }
	int getMaxUnits() const { return maxUnits_; }
	int getDefenseLevel() const { return defenseLevel_; }
	std::shared_ptr<Unit> getUnitById(int id) const;
	size_t getUnitCount() const { return units_.size(); }
	size_t getBuildingCount() const { return buildings_.size(); }

	int getX() const { return x_; }
	int getY() const { return y_; }
	int getRadius() const { return radius_; }

	bool contains(int px, int py) const {
		return std::abs(px - x_) <= radius_ && std::abs(py - y_) <= radius_;
	}

	char getSymbol() const {
		return 'B';
	}

	// --- Сеттеры для инициализации правил (setup) и восстановления Memento ---
	void setHealth(int hp) {
		if (hp < 0) {
			throw std::invalid_argument("Base health cannot be negative");
		}
		health_ = hp;
	}

	void setMaxUnits(int max) {
		if (max < 0) {
			throw std::invalid_argument("Base maxUnits cannot be negative");
		}
		if (static_cast<size_t>(max) < units_.size()) {
			throw std::logic_error("Cannot set maxUnits below current active unit count");
		}
		maxUnits_ = max;
	}

	void setDefenseLevel(int def) {
		if (def < 0) {
			throw std::invalid_argument("Base defenseLevel cannot be negative");
		}
		defenseLevel_ = def;
	}

	void setResources(const Resources& res) { resources_ = res; }

	void setPosition(int x, int y) {
		x_ = x;
		y_ = y;
	}

	void clearUnits() { units_.clear(); }

	void syncNextIds(int maxUnitId, int maxBuildingId) {
		if (maxUnitId >= nextUnitId_) nextUnitId_ = maxUnitId + 1;
		if (maxBuildingId >= nextBuildingId_) nextBuildingId_ = maxBuildingId + 1;
	}

	std::shared_ptr<Unit> createUnitWithId(int id, UnitType type, int x, int y);
};

inline std::ostream& operator<<(std::ostream& os, const Base& base) {
	os << "Base [HP=" << base.getHealth()
		<< ", Units=" << base.getUnitCount()
		<< ", Buildings=" << base.getBuildingCount() << "]";
	return os;
}