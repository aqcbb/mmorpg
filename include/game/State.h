#pragma once

#include <string>

class GameMediator;
class GameFacade;
class IGameRules;

enum class StateTransition {
    None,
    WaitingForAction,
    EndTurn,
    NextTurn,
    GameOver
};

class State {
public:
    virtual ~State() = default;

    virtual const char* getName() const = 0;

    virtual void enter(
        GameMediator& mediator,
        const IGameRules& rules,
        int& actionsLeft
    ) = 0;

    virtual StateTransition handleInput(
        const std::string& input,
        GameMediator& mediator,
        GameFacade& facade,
        const IGameRules& rules,
        int& actionsLeft
    ) = 0;

    virtual void exit() {}
};