#pragma once
#include <vector>
#include <memory>
#include <iostream>
#include "command/Command.h"

/**
 * @brief Журнал выполненных команд с поддержкой проверки обратимости при отмене.
 */
class CommandHistory {
private:
    std::vector<std::shared_ptr<Command>> history_;
public:
    void push(std::shared_ptr<Command> cmd) {
        if (cmd) {
            history_.push_back(std::move(cmd));
        }
    }

    std::shared_ptr<Command> pop() {
        if (history_.empty()) return nullptr;
        auto cmd = history_.back();
        history_.pop_back();
        return cmd;
    }

    void discardLast() {
        if (!history_.empty()) {
            history_.pop_back();
        }
    }

    void clear() { history_.clear(); }

    bool empty() const { return history_.empty(); }

    size_t size() const { return history_.size(); }

    /**
     * @brief Пытается отменить последнюю команду из истории через Command::undo().
     * @return true, если команда обратима и успешно отменена;
     *         false, если история пуста или команда необратима.
     */
    bool undo() {
        if (history_.empty()) {
            std::cout << "[History] History is empty.\n";
            return false;
        }

        auto cmd = history_.back();
        if (cmd && cmd->undo()) {
            history_.pop_back();
            std::cout << "[History] Last command undone successfully.\n";
            return true;
        }

        std::cout << "[History] Last command is irreversible and cannot be undone.\n";
        return false;
    }

    std::shared_ptr<Command> getLastCommand() const {
        if (history_.empty()) return nullptr;
        return history_.back();
    }
};