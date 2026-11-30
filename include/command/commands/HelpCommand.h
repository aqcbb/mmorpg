#pragma once
#include "command/Command.h"

class HelpCommand : public Command {
public:
	explicit HelpCommand(std::weak_ptr<GameMediator> m) : Command(m) {}
	void execute() override;
};