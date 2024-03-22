#include "save_system.hpp"
#include <fstream>

void SaveData::init() {
	// try loading game file
	std::fstream gameFile(save_path("save.json"));

}

void SaveData::saveGame() {

}

void SaveData::saveLevel(Level& level) {

}