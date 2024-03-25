#pragma once

// internal
#include "common.hpp"
#include "components.hpp"
#include <nlohmann/json.hpp>

using json = nlohmann::json;

class SaveData
{
public:
	SaveData() {
		init();
	}
	void init();
	void saveGame();
	void saveLevel();
	void savePlayer();
	void loadGame(); // load from file into gameData

	json getGameData() {
		return gameData;
	}
private:
	json gameData;


};

extern SaveData saveData;