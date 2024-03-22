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

	}
	void init();
	void saveGame();
	void saveLevel(Level& level);
private:
	json gameData;
	json levelData;


};