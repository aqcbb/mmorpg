#pragma once

#include <memory>
#include <stdexcept>
#include <type_traits>
#include <string>

#include "game/IGameRules.h"
#include "game/State.h"
#include "game/TurnStartState.h"
#include "game/WaitingForActionState.h"
#include "game/TurnEndState.h"
#include "game/GameOverState.h"

#include "mediator/GameMediator.h"
#include "facade/GameFacade.h"

template <typename Rules, int Players>
class Game {
    static_assert(Players == 1 || Players == 2,
        "Game supports only 1 or 2 players");

private:
    Rules rules_;

    std::shared_ptr<GameMediator> mediator_;
    std::shared_ptr<GameFacade> facade_;

    std::unique_ptr<State> currentState_;

    int actionsLeft_ = 0;
    bool configured_ = false;
    bool started_ = false;

    Game() = default;

    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    void changeState(StateTransition transition) {
        switch (transition) {
        case StateTransition::None:
            return;

        case StateTransition::WaitingForAction:
            currentState_ = std::make_unique<WaitingForActionState>();
            break;

        case StateTransition::EndTurn:
            currentState_ = std::make_unique<TurnEndState>();
            currentState_->enter(*mediator_, rules_, actionsLeft_);

            changeState(currentState_->handleInput(
                "", *mediator_, *facade_, rules_, actionsLeft_));
            return;

        case StateTransition::NextTurn:
            currentState_ = std::make_unique<TurnStartState>();
            currentState_->enter(*mediator_, rules_, actionsLeft_);

            changeState(currentState_->handleInput(
                "", *mediator_, *facade_, rules_, actionsLeft_));
            return;

        case StateTransition::GameOver:
            currentState_ = std::make_unique<GameOverState>();
            break;
        }

        if (currentState_) {
            currentState_->enter(*mediator_, rules_, actionsLeft_);
        }
    }

public:
    static Game& getInstance() {
        static Game instance;
        return instance;
    }

    void configure(
        std::shared_ptr<GameMediator> mediator,
        std::shared_ptr<GameFacade> facade
    ) {
        if (configured_) {
            throw std::logic_error("Game is already configured");
        }

        if (!mediator || !facade) {
            throw std::invalid_argument(
                "Mediator and Facade must not be null");
        }

        mediator_ = std::move(mediator);
        facade_ = std::move(facade);
        configured_ = true;
    }

    void start() {
        if (!configured_) {
            throw std::logic_error("Configure game before starting");
        }

        if (started_) {
            throw std::logic_error("Game has already been started");
        }

        rules_.setup(*mediator_);
        started_ = true;

        currentState_ = std::make_unique<TurnStartState>();
        currentState_->enter(*mediator_, rules_, actionsLeft_);

        changeState(currentState_->handleInput(
            "", *mediator_, *facade_, rules_, actionsLeft_));
    }

    void processInput(const std::string& input) {
        if (!started_ || !currentState_) {
            throw std::logic_error("Game has not been started");
        }

        StateTransition transition = currentState_->handleInput(
            input, *mediator_, *facade_, rules_, actionsLeft_);

        changeState(transition);
    }

    const char* getRulesName() const {
        return rules_.getName();
    }

    const char* getCurrentStateName() const {
        return currentState_
            ? currentState_->getName()
            : "NotStarted";
    }

    static constexpr int getPlayerCount() {
        return Players;
    }
};