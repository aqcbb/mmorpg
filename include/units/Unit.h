#pragma once
#include <string>
#include <ostream>
#include <memory>
#include <vector>
#include "attributes/Armor.h"
#include "attributes/Attack.h"
#include "attributes/Health.h"
#include "attributes/Mana.h"
#include "core/Position.h"
#include "units/UnitTypeInfo.h"
#include "units/UnitStatus.h"
#include "core/Resources.h"
#include "observer/IObservable.h"
#include "logging/ILogger.h"

class Unit : public IObservable {
protected:
    Health health;
    Armor armor;
    Attack attack;
    Mana mana;
    Resources inventory_;
    Point position;
    char symbol;
    int id_;
    std::string currentOrder_;
    std::shared_ptr<UnitTypeInfo> info_;
    std::vector<std::weak_ptr<IObserver>> observers_;
    std::shared_ptr<ILogger> logger_;
    UnitStatus status_;
    bool hasMovedThisTurn_ = false;
    bool hasActedThisTurn_ = false;

public:
    Unit(int hp, int arm, int dmg, int manaAmount, char sym, int id, std::shared_ptr<UnitTypeInfo> info, std::shared_ptr<ILogger> logger);
    virtual ~Unit() = default;

    virtual std::string getType() const = 0;
    virtual std::unique_ptr<Unit> clone() const = 0;

    virtual void move(Point newPos);
    virtual void attackUnit(Unit& target);
    int takeDamage(int dmg);
    void checkDeath(int dmg);

    void subscribe(std::shared_ptr<IObserver> observer) override;
    void unsubscribe(std::shared_ptr<IObserver> observer) override;
    void notify(const UnitEvent& event) override;

    int getId() const;
    Point getPosition() const;
    char getSymbol() const;
    bool isAlive() const;
    std::shared_ptr<UnitTypeInfo> getInfo() const;
    int getHealth() const;
    int getMaxHealth() const;
    int getArmorValue() const;
    int getDamageValue() const;
    virtual std::string getGlyph() const { return std::string(1, symbol); }

    StatusEffect getStatusEffect() const { return status_.type; }
    int getStatusDuration() const { return status_.duration; }
    int getPoisonDamage() const { return status_.damagePerTurn; }

    void setOrder(const std::string& order) { currentOrder_ = order; }
    std::string getOrder() const { return currentOrder_; }

    void heal(int amount);
    void boostAttack(int amount);
    void boostMana(int amount);
    int getMana() const;

    void addResources(const Resources& res);
    Resources getInventory() const;
    void clearInventory();

    void applyStatus(StatusEffect type, int duration, int damage = 0);
    bool isStunned() const { return status_.type == StatusEffect::Stunned; }
    bool isPoisoned() const { return status_.type == StatusEffect::Poisoned; }
    bool hasMoved() const { return hasMovedThisTurn_; }
    void setMoved(bool moved) { hasMovedThisTurn_ = moved; }
    void updateStatus();
    bool hasActed() const { return hasActedThisTurn_; }
    void setActed(bool acted) { hasActedThisTurn_ = acted; }
    
    void setId(int id) { id_ = id; }
    void setHealth(int current, int max) { health = Health(current, max); }
    void setAttack(int dmg) { attack = Attack(dmg); }
    void setArmor(int arm) { armor = Armor(arm); }
    void setMana(int m) { mana = Mana(m, mana.getMax()); }
    void setPosition(Point newPos) { position = newPos; }
};

inline std::ostream& operator<<(std::ostream& os, const Unit& unit) {
    os << "Unit [ID=" << unit.getId()
        << ", Type=" << unit.getType()
        << ", HP=" << unit.getHealth()
        << ", Pos=(" << unit.getPosition().x << "," << unit.getPosition().y << ")]";
    return os;
}