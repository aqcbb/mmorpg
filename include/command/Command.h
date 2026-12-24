#pragma once
#include <memory>

class GameMediator;

/**
 * @brief Базовый интерфейс игровой команды (паттерн Command).
 *
 * Контракт отмены действия:
 * - execute(): выполняет действие через GameMediator.
 * - undo(): пытается откатить эффект команды.
 *   Возвращает true, если отмена выполнена успешно.
 *   Возвращает false, если операция необратима (например, атака, завершение хода)
 *   или отмена невозможна в текущем состоянии.
 */
class Command {
protected:
	std::weak_ptr<GameMediator> mediator_;

public:
	explicit Command(std::weak_ptr<GameMediator> mediator) : mediator_(std::move(mediator)) {}

	virtual ~Command() = default;
	virtual void execute() = 0;
	virtual bool undo() { return false; }
};