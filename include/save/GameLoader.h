#pragma once
#include "save/GameMemento.h"
#include <string>

class GameLoader {
public:
	static GameMemento load(const std::string& filename);
};