#pragma once

#include <memory>
#include <stdexcept>
#include <type_traits>
#include <string>
#include <array>
#include <iostream>
#include <sstream>

#include "core/Colors.h"
#include "game/IGameRules.h"
#include "game/State.h"
#include "game/TurnStartState.h"
#include "game/WaitingForActionState.h"
#include "game/TurnEndState.h"
#include "game/GameOverState.h"

#include "mediator/GameMediator.h"
#include "facade/GameFacade.h"
#include "logging/LogEvent.h"

template <typename Rules, int Players>
class Game;

template <typename Rules, int Players>
class GameBase {
    static_assert(std::is_base_of_v<IGameRules, Rules>,
        "Rules must inherit from IGameRules");
    static_assert(Players == 1 || Players == 2,
        "Game supports only 1 or 2 players");

protected:
    Rules rules_;

    std::shared_ptr<GameMediator> mediator_;
    std::shared_ptr<GameFacade> facade_;

    std::unique_ptr<State> currentState_;

    int actionsLeft_ = 0;
    int currentPlayer_ = 0;
    bool configured_ = false;
    bool started_ = false;

    GameBase() = default;
    virtual ~GameBase() = default;

    GameBase(const GameBase&) = delete;
    GameBase& operator=(const GameBase&) = delete;
    GameBase(GameBase&&) = delete;
    GameBase& operator=(GameBase&&) = delete;

    void nextTurn() {
        changeState(StateTransition::NextTurn);
    }

    virtual void onNextTurn() {
        currentPlayer_ = rules_.getStartingPlayer();
    }

    virtual void onGameOver() {}

    void changeState(StateTransition transition) {
        if (transition == StateTransition::None) {
            return;
        }

        if (currentState_) {
            currentState_->exit();
        }

        switch (transition) {
        case StateTransition::None:
            return;

        case StateTransition::WaitingForAction:
            currentState_ = std::make_unique<WaitingForActionState>();
            break;

        case StateTransition::EndTurn:
            currentState_ = std::make_unique<TurnEndState>();
            if (mediator_ && mediator_->getLogger()) {
                mediator_->getLogger()->log(LogEvent("INFO", "STATE", "Transitioned to TurnEndState"));
            }
            currentState_->enter(*mediator_, rules_, actionsLeft_, currentPlayer_);

            changeState(currentState_->handleInput(
                "", *mediator_, *facade_, rules_, actionsLeft_, currentPlayer_));
            return;

        case StateTransition::NextTurn:
            onNextTurn();
            if (mediator_) {
                mediator_->setPlayerContext(Players, currentPlayer_);
            }
            currentState_ = std::make_unique<TurnStartState>();
            if (mediator_ && mediator_->getLogger()) {
                mediator_->getLogger()->log(LogEvent("INFO", "STATE", "Transitioned to TurnStartState"));
            }
            currentState_->enter(*mediator_, rules_, actionsLeft_, currentPlayer_);

            changeState(currentState_->handleInput(
                "", *mediator_, *facade_, rules_, actionsLeft_, currentPlayer_));
            return;

        case StateTransition::GameOver:
            onGameOver();
            currentState_ = std::make_unique<GameOverState>();
            break;
        }

        if (currentState_) {
            if (mediator_ && mediator_->getLogger()) {
                mediator_->getLogger()->log(
                    LogEvent("INFO", "STATE", std::string("Transitioned to ") + currentState_->getName())
                );
            }
            currentState_->enter(*mediator_, rules_, actionsLeft_, currentPlayer_);
        }
    }

public:
    static Game<Rules, Players>& getInstance() {
        static Game<Rules, Players> instance;
        return instance;
    }

    virtual void configure(
        std::shared_ptr<GameMediator> mediator,
        std::shared_ptr<GameFacade> facade
    ) {
        if (configured_) {
            throw std::logic_error(
                "Game is already configured. Call reset() before reconfiguring.");
        }

        if (!mediator || !facade) {
            throw std::invalid_argument(
                "Mediator and Facade must not be null");
        }

        mediator_ = std::move(mediator);
        facade_ = std::move(facade);
        configured_ = true;
    }

    virtual void reset() {
        currentState_.reset();
        if (mediator_) {
            mediator_->setRules(nullptr);
        }
        mediator_.reset();
        facade_.reset();
        actionsLeft_ = 0;
        currentPlayer_ = 0;
        configured_ = false;
        started_ = false;
    }

    virtual void start() {
        if (!configured_) {
            throw std::logic_error("Configure game before starting");
        }

        if (started_) {
            throw std::logic_error("Game has already been started");
        }

        currentPlayer_ = rules_.getStartingPlayer() % Players;
        mediator_->setPlayerContext(Players, currentPlayer_);
        mediator_->setRules(&rules_);
        rules_.setup(*mediator_, Players);
        started_ = true;

#ifdef _WIN32
        system("cls");
#else
        system("clear");
#endif
        facade_->renderMap();

        std::cout << Color::YELLOW << "\n[COMMANDS]\n"
            << Color::LIGHT_YELLOW << "help  (show all available commands)\n"
            << "stats (show game statistics)\n"
            << "save <filename> \n"
            << "load <filename>\n"
            << "restart (back to mode menu)\n"
            << "exit  (quit game)\n\n" << Color::RESET;

        currentState_ = std::make_unique<TurnStartState>();
        currentState_->enter(*mediator_, rules_, actionsLeft_, currentPlayer_);

        changeState(currentState_->handleInput(
            "", *mediator_, *facade_, rules_, actionsLeft_, currentPlayer_));
    }

    virtual void processInput(const std::string& input) {
        if (!started_ || !currentState_) {
            throw std::logic_error("Game has not been started");
        }

        StateTransition transition = currentState_->handleInput(
            input, *mediator_, *facade_, rules_, actionsLeft_, currentPlayer_);

        changeState(transition);
    }

    bool isGameOver() const {
        return currentState_ &&
            std::string(currentState_->getName()) == "GameOverState";
    }

    int getCurrentPlayer() const {
        return currentPlayer_;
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

template <typename Rules, int Players>
class Game : public GameBase<Rules, Players> {
    friend class GameBase<Rules, Players>;
private:
    Game() = default;
};

template <typename Rules>
class Game<Rules, 2> : public GameBase<Rules, 2> {
    friend class GameBase<Rules, 2>;
private:
    std::array<int, 2> scores_{ 0, 0 };

    Game() = default;

    bool ownsUnit(int playerIndex, int unitId) const {
        return ((unitId - 1) % 2) == playerIndex;
    }

    bool validatePlayerOwnership(const std::string& input) const {
        std::istringstream iss(input);
        std::string cmd;
        iss >> cmd;

        if (cmd == "move" || cmd == "attack" || cmd == "collect" || cmd == "heal") {
            int unitId = 0;
            if (iss >> unitId) {
                if (!ownsUnit(this->currentPlayer_, unitId)) {
                    std::cout << "[PvP] Unit ID " << unitId
                        << " belongs to Player " << (2 - this->currentPlayer_) << "!\n> ";
                    return false;
                }
            }
        }
        return true;
    }

protected:
    void onNextTurn() override {
        this->currentPlayer_ = (this->currentPlayer_ + 1) % 2;
        std::cout << "\n--- Switching turn to Player "
            << (this->currentPlayer_ + 1)
            << " | Score: P1=" << scores_[0]
            << " vs P2=" << scores_[1] << " ---\n";
    }

    void onGameOver() override {
        std::cout << "\n=== 2-PLAYER MATCH RESULTS ===\n";
        std::cout << "Player 1 score: " << scores_[0] << "\n";
        std::cout << "Player 2 score: " << scores_[1] << "\n";
        if (scores_[0] > scores_[1]) {
            std::cout << "Winner: Player 1!\n";
        }
        else if (scores_[1] > scores_[0]) {
            std::cout << "Winner: Player 2!\n";
        }
        else {
            std::cout << "Result: Draw!\n";
        }
    }

public:
    void reset() override {
        GameBase<Rules, 2>::reset();
        scores_ = { 0, 0 };
    }

    void start() override {
        GameBase<Rules, 2>::start();
        std::cout << "[PvP Mode] Player 1 controls odd Unit IDs (1, 3, ...), "
            << "Player 2 controls even Unit IDs (2, 4, ...).\n> ";
    }

    void processInput(const std::string& input) override {
        if (!this->isGameOver() && !validatePlayerOwnership(input)) {
            return;
        }

        int unitsBefore = 0;
        int capturedBefore = 0;
        if (this->mediator_) {
            if (auto unitMgr = this->mediator_->getUnitManager()) {
                unitsBefore = static_cast<int>(unitMgr->getAllUnits().size());
            }
            for (const auto& cp : this->rules_.getControlPoints()) {
                if (cp.isCaptured()) ++capturedBefore;
            }
        }

        GameBase<Rules, 2>::processInput(input);

        if (this->mediator_) {
            if (auto unitMgr = this->mediator_->getUnitManager()) {
                int unitsAfter = static_cast<int>(unitMgr->getAllUnits().size());
                if (unitsAfter < unitsBefore) {
                    scores_[this->currentPlayer_] += 100 * (unitsBefore - unitsAfter);
                }
            }

            int capturedAfter = 0;
            for (const auto& cp : this->rules_.getControlPoints()) {
                if (cp.isCaptured()) ++capturedAfter;
            }
            if (capturedAfter > capturedBefore) {
                int bonus = 250 * (capturedAfter - capturedBefore);
                scores_[this->currentPlayer_] += bonus;
                std::cout << "[PvP] Player " << (this->currentPlayer_ + 1)
                    << " earned +" << bonus << " pts for capturing a control point!\n";
            }
        }

        if (input.rfind("collect", 0) == 0) {
            scores_[this->currentPlayer_] += 25;
        }
    }

    int getPlayerScore(int playerIndex) const {
        if (playerIndex < 0 || playerIndex > 1) return 0;
        return scores_[playerIndex];
    }
};