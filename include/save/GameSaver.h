#pragma once
#include "save/GameMemento.h"
#include <string>

class GameFacade;

class GameSaver {
public:
	static void save(GameFacade& facade, const std::string& filename);
};