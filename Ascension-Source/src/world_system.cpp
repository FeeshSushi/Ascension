// Header
#include "world_system.hpp"
#include "world_init.hpp"

// stlib
#include <cassert>
#include <sstream>
#include <fstream>		// for reading text files
#include <iostream>
#include <string>

#include "physics_system.hpp"
// #include "render_system.hpp"

using namespace std;

// Game configuration
const size_t MAX_EAGLES = 1;
const size_t MAX_BUG = 05;
const size_t EAGLE_DELAY_MS = 2000 * 3;
const size_t BUG_DELAY_MS = 5000 * 3;
bool showMovementControls = true;
std::string currLevel = "";
std::string defaultLevel = "../../../src/levels/level1.txt";

// Create the bug world
WorldSystem::WorldSystem()
	: points(0)
	, next_eagle_spawn(0.f)
	, next_bug_spawn(0.f) {
	// Seeding rng with random device
	rng = std::default_random_engine(std::random_device()());
}

WorldSystem::~WorldSystem() {
	// Destroy music components
	if (background_music != nullptr)
		Mix_FreeMusic(background_music);
	if (chicken_dead_sound != nullptr)
		Mix_FreeChunk(chicken_dead_sound);
	if (chicken_eat_sound != nullptr)
		Mix_FreeChunk(chicken_eat_sound);
	Mix_CloseAudio();

	// Destroy all created components
	registry.clear_all_components();

	// Close the window
	glfwDestroyWindow(window);
}

// Debugging
namespace {
	void glfw_err_cb(int error, const char *desc) {
		fprintf(stderr, "%d: %s", error, desc);
	}
}

// World initialization
// Note, this has a lot of OpenGL specific things, could be moved to the renderer
GLFWwindow* WorldSystem::create_window() {
	///////////////////////////////////////
	// Initialize GLFW
	glfwSetErrorCallback(glfw_err_cb);
	if (!glfwInit()) {
		fprintf(stderr, "Failed to initialize GLFW");
		return nullptr;
	}

	//-------------------------------------------------------------------------
	// If you are on Linux or Windows, you can change these 2 numbers to 4 and 3 and
	// enable the glDebugMessageCallback to have OpenGL catch your mistakes for you.
	// GLFW / OGL Initialization
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GL_TRUE);
#if __APPLE__
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
	glfwWindowHint(GLFW_RESIZABLE, 0);

	// Create the main window (for rendering, keyboard, and mouse input)
	const GLFWvidmode* mode = glfwGetVideoMode(glfwGetPrimaryMonitor());

	int width_px = mode->width;
	int height_px = mode->height;

	// set 4th parameter to "glfwGetPrimaryMonitor()" to make it full screen
	// window = glfwCreateWindow(width_px, height_px, "Ascension", glfwGetPrimaryMonitor(), nullptr);

	// windowed version of create window for debugging purposes
	window = glfwCreateWindow(1920, 1080, "Ascension", nullptr, nullptr);

	if (window == nullptr) {
		fprintf(stderr, "Failed to glfwCreateWindow");
		return nullptr;
	}

	// Setting callbacks to member functions (that's why the redirect is needed)
	// Input is handled using GLFW, for more info see
	// http://www.glfw.org/docs/latest/input_guide.html
	glfwSetWindowUserPointer(window, this);
	auto key_redirect = [](GLFWwindow* wnd, int _0, int _1, int _2, int _3) { ((WorldSystem*)glfwGetWindowUserPointer(wnd))->on_key(_0, _1, _2, _3); };
	auto cursor_pos_redirect = [](GLFWwindow* wnd, double _0, double _1) { ((WorldSystem*)glfwGetWindowUserPointer(wnd))->on_mouse_move({ _0, _1 }); };
	glfwSetKeyCallback(window, key_redirect);
	glfwSetCursorPosCallback(window, cursor_pos_redirect);

	//////////////////////////////////////
	// Loading music and sounds with SDL
	if (SDL_Init(SDL_INIT_AUDIO) < 0) {
		fprintf(stderr, "Failed to initialize SDL Audio");
		return nullptr;
	}
	if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) == -1) {
		fprintf(stderr, "Failed to open audio device");
		return nullptr;
	}

	background_music = Mix_LoadMUS(audio_path("BEGINNINGS.wav").c_str());
	chicken_dead_sound = Mix_LoadWAV(audio_path("chicken_dead.wav").c_str());
	chicken_eat_sound = Mix_LoadWAV(audio_path("chicken_eat.wav").c_str());

	if (background_music == nullptr || chicken_dead_sound == nullptr || chicken_eat_sound == nullptr) {
		fprintf(stderr, "Failed to load sounds\n %s\n %s\n %s\n make sure the data directory is present",
			audio_path("BEGINNINGS.wav").c_str(),
			audio_path("chicken_dead.wav").c_str(),
			audio_path("chicken_eat.wav").c_str());
		return nullptr;
	}

	return window;
}

void WorldSystem::init(RenderSystem* renderer_arg) {
	this->renderer = renderer_arg;
	// Playing background music indefinitely
	Mix_PlayMusic(background_music, -1);
	fprintf(stderr, "Loaded music\n");

	gameManager = createGameManager();

	initPlayer();

	// Set all states to default
    restart_game();
}

void WorldSystem::initPlayer() {
	player = createPlayer(renderer, { 256, 628 });
	Camera& cam = registry.cameras.components[0];

	// aspect ratio scaling
	int width_px, height_px;
	glfwGetWindowSize(window, &width_px, &height_px);
	cam.dims[0] = ((float) width_px / (float) height_px) * cam.dims[1];
}

// Update our game world
bool WorldSystem::step(float elapsed_ms_since_last_update) {

	stepBackgrounds();

	// Updating window title with points
	/*
	std::stringstream title_ss;
	title_ss << "Points: " << points;
	*/
	//Entity& player = registry.deadlys.entities[0];
	//Motion& motion = registry.motions.get(player);
	//title_ss << "Speed: " << motion.velocity.x;
	//glfwSetWindowTitle(window, title_ss.str().c_str());

	// Remove debug info from the last step
	while (registry.debugComponents.entities.size() > 0)
	    registry.remove_all_components_of(registry.debugComponents.entities.back());

	// Removing out of screen entities
	auto& motions_registry = registry.motions;

	// Remove entities that leave the screen on the left side
	// Iterate backwards to be able to remove without unterfering with the next object to visit
	// (the containers exchange the last element with the current)
	for (int i = (int)motions_registry.components.size()-1; i>=0; --i) {
	    Motion& motion = motions_registry.components[i];
		if (motion.position.x + abs(motion.scale.x) < 0.f) {
			if(!registry.players.has(motions_registry.entities[i])) // don't remove the player
				registry.remove_all_components_of(motions_registry.entities[i]);
		}
	}

	///////////////////////////////////////////////////////
	// DISABLED FOR NOW
	//////////////////////////////////////////////////////
	/*
	// Spawning new eagles
	next_eagle_spawn -= elapsed_ms_since_last_update * current_speed;
	if (registry.deadlys.components.size() <= MAX_EAGLES && next_eagle_spawn < 0.f) {
		// Reset timer
		next_eagle_spawn = (EAGLE_DELAY_MS / 2) + uniform_dist(rng) * (EAGLE_DELAY_MS / 2);
		// Create eagle with random initial position
        createEnemy(renderer, vec2(50.f + uniform_dist(rng) * (window_width_px - 100.f), 100.f));
	}

	// Spawning new bug
	next_bug_spawn -= elapsed_ms_since_last_update * current_speed;
	if (registry.eatables.components.size() <= MAX_BUG && next_bug_spawn < 0.f) {
		// !!!  TODO A1: Create new bug with createBug({0,0}), as for the Eagles above
	}
	*/

	/*
	if (registry.deadlys.entities.size() > 0) {
		Motion& motion = registry.motions.get(registry.deadlys.entities[0]);
		if (motion.position.x < 32.f || motion.position.x > 380.f) { // Enemy spawn at (325, 550)
	
			motion.velocity.x = -motion.velocity.x;
			motion.scale *= -1;
		}
	}
	if (registry.deadlys.entities.size() > 0) { //UPDATED IN MERGE WITH ENEMYAI
		Entity entity = registry.deadlys.entities[1];
		Motion& eMotion = registry.motions.get(entity);
		Motion& pMotion = registry.motions.get(registry.players.entities[0]); // Assuming there is only one player
		if (pMotion.position.x - eMotion.position.x > 1.f) {
			eMotion.velocity.x = eMotion.speed;
			eMotion.scale = vec2(abs(eMotion.scale.x)*-1.f, abs(eMotion.scale.y));
		}
		else if (pMotion.position.x - eMotion.position.x < 1.f) {
			eMotion.velocity.x = -eMotion.speed;
			eMotion.scale = abs(eMotion.scale);
		}
		else {
			eMotion.velocity.x = 0.f;
		}
	}*/

	//// follow the player
	//for (Entity entity : registry.deadlys.entities) {
	//	Motion& eMotion = registry.motions.get(entity);
	//	Motion& pMotion = registry.motions.get(registry.players.entities[0]); // Assuming there is only one player

	//	eMotion.direction.x = pMotion.position.x - eMotion.position.x;
	//	eMotion.direction.y = pMotion.position.y - eMotion.position.y;

	//	float hyp = sqrt(eMotion.direction.x * eMotion.direction.x + eMotion.position.y * eMotion.direction.y);
	//	eMotion.direction.x /= hyp;
	//	eMotion.direction.y /= hyp;

	//	eMotion.position.x += eMotion.direction.x * 2;
	//	eMotion.position.y += eMotion.direction.y * 2;
	//}

	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	// TODO A2: HANDLE EGG SPAWN HERE
	// DON'T WORRY ABOUT THIS UNTIL ASSIGNMENT 2
	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
  
	// Processing the chicken state
	assert(registry.screenStates.components.size() <= 1);
    ScreenState &screen = registry.screenStates.components[0];

    float min_counter_ms = 3000.f;
	for (Entity entity : registry.deathTimers.entities) {
		// progress timer
		DeathTimer& counter = registry.deathTimers.get(entity);
		counter.counter_ms -= elapsed_ms_since_last_update;
		if(counter.counter_ms < min_counter_ms){
		    min_counter_ms = counter.counter_ms;
		}

		// restart the game once the death timer expired
		if (counter.counter_ms < 0) {
			registry.deathTimers.remove(entity);
			screen.darken_screen_factor = 0;
            restart_game();
			return true;
		}
	}


	////////////////////////////////////////////////////////////
	// MOVEMENT SYSTEM
	//////////////////////////////////////////////////////////////
	/*for (Entity entity : registry.players.entities) {
		Motion& motion = registry.motions.get(entity);
		Mob& mob = registry.mobs.get(entity);
		if (mob.dashLeftCounter_ms > 0) {
			mob.dashLeftCounter_ms -= elapsed_ms_since_last_update;
		}
		else {
			mob.dashLeftCounter_ms = 0;
		}
		if (mob.dashRightCounter_ms > 0) {
			mob.dashRightCounter_ms -= elapsed_ms_since_last_update;
		}
		else {
			mob.dashRightCounter_ms = 0;
		}
	};*/
	// Player stealth and invincibility timer 
	for (Entity entity : registry.players.entities) {
		if (registry.stealth.has(entity)) {
			Stealth& s = registry.stealth.get(entity);
			if (s.timer > 0) {
				if (!registry.colors.has(entity)) registry.colors.insert(entity, { 0.5f, 0.2f, 0.2f });
				s.timer -= elapsed_ms_since_last_update;
			}
			else {
				s.timer = PLAYER_STEALTH_TIMER;
				registry.stealth.remove(entity);
				registry.colors.remove(entity);

			}
		}
	}

	for (Entity entity : registry.invincibilityTimers.entities) {
		InvincibilityTimer& invincibilityTimer = registry.invincibilityTimers.get(entity);
		if (invincibilityTimer.flash_count > 0) {
			invincibilityTimer.flash_count -= elapsed_ms_since_last_update;
		}
		else {
			invincibilityTimer.flash_count = invincibilityTimer.flash_counter_ms;
			invincibilityTimer.flash = !invincibilityTimer.flash;
			invincibilityTimer.curr_flash_count++;
		}
		if (invincibilityTimer.invinc_counter_ms > 0) {
			invincibilityTimer.invinc_counter_ms -= elapsed_ms_since_last_update;
		}
		else {
			registry.invincibilityTimers.remove(entity);
		}
	}



	for (Entity entity : registry.dmgTimers.entities) {
		DamageTimer& dmgTimer = registry.dmgTimers.get(entity);
		if (dmgTimer.counter_ms > 0) {
			dmgTimer.counter_ms -= elapsed_ms_since_last_update;
			Motion& motion = registry.motions.get(entity);
			Motion& player_motion = registry.motions.get(registry.players.entities[0]);
			motion.position.x = player_motion.position.x + player_motion.scale.x/2;
			motion.position.y = player_motion.position.y;
			
		} else {
			registry.remove_all_components_of(entity);
		}
	}


	for (Entity entity : registry.deadlys.entities) {
		if (registry.motions.has(entity)) {
			Physics& physics = registry.physicsObjs.get(entity);
			if (physics.velocity.x != 0) {
				if (!registry.runAnimations.has(entity)) {
					registry.runAnimations.insert(entity, RunAnimation(8, 1));
				}
			}
			else {
				registry.runAnimations.remove(entity);
				registry.renderRequests.remove(entity);
				registry.renderRequests.insert(
					entity,
					{
						TEXTURE_ASSET_ID::ENEMY,
						EFFECT_ASSET_ID::TEXTURED,
						GEOMETRY_BUFFER_ID::SPRITE
					}
				);
			}

			Deadly& deadly = registry.deadlys.get(entity);
			if (deadly.state == ENEMY_STATE_ID::ALERT && deadly.alertTimer > 0) {
				deadly.alertTimer -= elapsed_ms_since_last_update;
			}
			if (deadly.state == ENEMY_STATE_ID::CHASE && deadly.chaseTimer > 0) {
				deadly.chaseTimer -= elapsed_ms_since_last_update;
			}
		}
	}

	if (!registry.physicsObjs.get(player).inAir) {
		registry.jumpUpAnimations.remove(player);
	}

	Motion& motion = registry.motions.get(player);
	Mob& mob = registry.mobs.get(player);

	// assuming the player will always be present here
	Player& playerStruct = registry.players.get(player);
	Physics& physics = registry.physicsObjs.get(player);

	//if (mob.falling && physics.inAir) {
	if (physics.inAir) {
		//std::cout << "world system detected that the player is falling " << elapsed_ms_since_last_update << std::endl;
		registry.jumpUpAnimations.remove(player);
		registry.runAnimations.remove(player);
		registry.jumpUpAnimations.insert(player, JumpUpAnimation(5, 3));
		playerStruct.is_falling = true;
	}

	if (!physics.inAir && playerStruct.is_falling && physics.velocity.y == 0) {
		//std::cout << "world system detected that the player has landed from a fall " << elapsed_ms_since_last_update << std::endl;
		playerStruct.is_falling = false;
		registry.renderRequests.remove(player);
		registry.renderRequests.insert(
			player,
			{
				TEXTURE_ASSET_ID::PLAYER,
				EFFECT_ASSET_ID::TEXTURED,
				GEOMETRY_BUFFER_ID::SPRITE
			}
		);
	}



	//if (!motion.on_solid && motion.velocity.y > 0) {
	//	std::cout << "player is falling!" << std::endl;
	//	std::cout << motion.on_solid << std::endl;
	//	std::cout << motion.velocity.y << std::endl;
	//}



	//Player& playerStruct = registry.players.get(player);

	//if (motion.on_solid && !playerStruct.key_left && !playerStruct.key_right && !playerStruct.key_jump) {
	//	//registry.runAnimations.remove(player);
	//	if()
	//	registry.renderRequests.remove(player);
	//	registry.renderRequests.insert(
	//		player,
	//		{
	//			TEXTURE_ASSET_ID::PLAYER,
	//			EFFECT_ASSET_ID::TEXTURED,
	//			GEOMETRY_BUFFER_ID::SPRITE
	//		}
	//	);

	//}
	// reduce window brightness if any of the present chickens is dying
	screen.darken_screen_factor = 1 - min_counter_ms / 3000;

	// !!! TODO A1: update LightUp timers and remove if time drops below zero, similar to the death counter
	return true;
}


void WorldSystem::checkQuests() {
	QuestManager& qm = registry.questmanagers.get(gameManager);

	std::vector<int> completedQuests;
	// 
	for (int i = qm.openQuests.size() - 1; i >= 0; i--) {
		int q = qm.openQuests[i];
		bool questComplete = true;

		Quest tq = *quests.quest_list[q];
		
		map<ITEM, int>::iterator it;
		std::cout << "Checking quest " << tq.name << "...";

		for (it = tq.itemRequirements.begin(); it != tq.itemRequirements.end(); it++) {
			if (qm.inventory[(int) it->first] < it->second) {
				questComplete = false;
			}
		}

		if (questComplete) {
			std::cout << " quest Complete!" << std::endl;
			// subtract from inventory
			for (it = tq.itemRequirements.begin(); it != tq.itemRequirements.end(); it++) {
				qm.inventory[(int)it->first] -= it->second;
			}
			// unlock new quests

			for (int nq : tq.childQuests) {
				Quest openQuest = *quests.quest_list[nq];
				std::cout << "New quest unlocked: " << openQuest.name << std::endl;
				qm.openQuests.push_back(nq);
			}

			// set inventory for deletion
			completedQuests.push_back(i);
		}
		else {
			std::cout << " still not done" << std::endl;
		}

	}

	
	for (int cq : completedQuests) {
		qm.openQuests.erase(qm.openQuests.begin() + cq);
	}
}

void WorldSystem::addToInventory(Item& item) {
	QuestManager& qm = registry.questmanagers.get(gameManager);

	qm.inventory[(int)item.item_id]++;
}

void WorldSystem::stepBackgrounds() {
	auto& playerCamera = registry.cameras.get(player);
	auto& background_registry = registry.backgrounds;

	for (uint i = 0; i < background_registry.size(); i++) {
		Entity backgroundEntity = background_registry.entities[i];

		Background& background = background_registry.get(backgroundEntity);
		Motion& backgroundMotion = registry.motions.get(backgroundEntity);

		backgroundMotion.position[0] = background.dist * (playerCamera.position[0] - background.initPos[0]) + background.initPos[0];
		backgroundMotion.position[1] = 0.1 * background.dist * (playerCamera.position[1] - background.initPos[1]) + background.initPos[1];
	}

	return;
}

void loadGeometryFile(RenderSystem* renderer, string levelFile) {
	
	fstream file(levelFile);
	float starting_x_coord = 0.0, max_width = 0.0;
	int line_num = 0;

	// TEMP
	// createDoor(renderer, { 512., 628. }, { 1000., 1000. }, levels.forestLevel, false);

	if (file.is_open()) {
		string stringLine;
		while (getline(file, stringLine)) {
			//only expecting 0s and 1s
			for (uint i = 0; i < stringLine.size(); i++) {
				char c = stringLine[i];
				if (c == '1' || c == '5') {
					int solidRowSize = 1;
					uint j = i + 1;
					float end_x_coord = starting_x_coord;
					while (j < stringLine.size() && stringLine[j] == c) {
						j++;
						solidRowSize++;
						end_x_coord += WALL_TILE_SIZE;
					}
					i = j - 1;
					float centre_x = (starting_x_coord + end_x_coord) / 2, width = solidRowSize * WALL_TILE_SIZE;
					Entity solid = createSolid(renderer, { centre_x, line_num * WALL_TILE_SIZE }, { width, WALL_TILE_SIZE }, c == '5');
					starting_x_coord += (solidRowSize - 1) * WALL_TILE_SIZE;
					// registry.invisibles.emplace(solid);
				}
				if (c == '2') {
					createGrass(renderer, { starting_x_coord, line_num * WALL_TILE_SIZE });
				}
				if (c == 'i') {
					createItem(renderer, { starting_x_coord, line_num * WALL_TILE_SIZE }, true, false);
				}
				if (c == '3') {
					createEnemy(renderer, { starting_x_coord, line_num * WALL_TILE_SIZE });
					std::cout << "Creating enemy at " << (int)starting_x_coord << ", " << line_num * WALL_TILE_SIZE << std::endl;
				}
				if (c == '4') {
					createCameraTether(renderer, { starting_x_coord, line_num * WALL_TILE_SIZE }, { 1080, 720 }, 1.4);
				}
				
				starting_x_coord += WALL_TILE_SIZE;
			}
			max_width = starting_x_coord > max_width ? starting_x_coord : max_width;
			starting_x_coord = 0.0;
			line_num++;
		}
	}

	file.close();

	Camera& cam = registry.cameras.components[0];
	cam.bounds = { max_width, line_num * WALL_TILE_SIZE };
}


void WorldSystem::loadLevel(Level& level) {
	// with the current window size, this function expects an 11 x 21 rectangle of 0s and 1s

	for (auto& b : level.backgrounds) {
		createBackground(
			renderer,
			b.initPos,
			b.asset,
			b.scale,
			b.dist
		);
	}

	// Create a new chicken

	// render the arrow keys to move prompt above player
	if (showMovementControls == true) {
		showMovementControls = false;
		registry.drawInits.emplace(player);
		registry.drawInits.get(player).x = registry.motions.get(player).position.x;
		registry.drawInits.get(player).y = registry.motions.get(player).position.y;
	}

	string level_file = level_path(level.levelFile);
	loadGeometryFile(renderer, level_file);

	// load transitions
	for (auto& t : level.doors) {
		createDoor(renderer, t.createPosition, t.nextPos, t.scale, *levels.level_list[t.levelIndex], t.needsInteract);
	}
}

void WorldSystem::loadLevel(string filepath) {
	// with the current window size, this function expects an 11 x 21 rectangle of 0s and 1s
	

	/*
	*/
	createBackground(renderer, vec2(5748., 596.), TEXTURE_ASSET_ID::BG_FOREST_1_3, vec2(1.004 * 11520., 1.004 * 1216.), 0.8);
	createBackground(renderer, vec2(5748., 596.), TEXTURE_ASSET_ID::BG_FOREST_1_2, vec2(1.004 * 11520., 1.004 * 1216.), 0.5);
	createBackground(renderer, vec2(5748., 596.), TEXTURE_ASSET_ID::BG_FOREST_1_1, vec2(1.004 * 11520., 1.004 * 1216.), 0.2);
	createBackground(renderer, vec2(5748., 596.), TEXTURE_ASSET_ID::BG_FOREST_1_0, vec2(1.004 * 11520., 1.004 * 1216.), 0.0);

	// create transitions
	/*for (Entity entity : registry.transitions.entities) {
		if (registry.transitions.get(entity).appearsIn == currLevel) {
			renderDoor(entity);
		}
	}*/
	
	
	// Create a new chicken
	Camera& cam = registry.cameras.components[0];


	// render the arrow keys to move prompt above player
	if (showMovementControls == true) {
		showMovementControls = false;
		registry.drawInits.emplace(player);
		registry.drawInits.get(player).x = registry.motions.get(player).position.x;
		registry.drawInits.get(player).y = registry.motions.get(player).position.y;
	}

	// invisible wall test
	// Entity invis = createSolid(renderer, { 100,100 });
	// registry.invisibles.emplace(invis);

	// Create a consumable item (disappears upon interaction)
	// consumable = createItem(renderer, { window_width_px / 2 - 80, window_height_px / 3 }, true, false);

	// Create an item that changes upon interaction
	// changingItem = createItem(renderer, { window_width_px / 2 + 80, window_height_px / 3 }, false, true);

	string level_file = filepath;
	fstream file(level_file);
	currLevel = level_file;
	
	// if (currLevel == "../../../src/levels/milestone1.txt") {
	// 	createDoor(renderer, { 250, 250 }, "../../../src/levels/level1.txt", "../../../src/levels/milestone1.txt");
	// }
	// else if (currLevel == "../../../src/levels/level1.txt") {
	// 	createDoor(renderer, { 250, 250 }, "../../../src/levels/milestone1.txt", "../../../src/levels/level1.txt");
	// }

	loadGeometryFile(renderer, level_file);

	// hard coding interactables ;-; for now at least -- items from top to bottom are left to right in game
	
	// createSpecificItem(renderer, { 256 * 3, window_height_px - 150 }, { 40, 40 }, true, false, TEXTURE_ASSET_ID::APPLE);
	// createSpecificItem(renderer, { 256 * 5 - 90, window_height_px - 200 }, { 40, 40 }, true, false, TEXTURE_ASSET_ID::APPLE);
	// createSpecificItem(renderer, { 256 * 7 - 50, window_height_px - 175 }, { 40, 40 }, true, false, TEXTURE_ASSET_ID::APPLE);

	// createSpecificItem(renderer, { 256 * 11, window_height_px + 350 }, { 35, 35 }, true, false, TEXTURE_ASSET_ID::BLUEBERRY);
	// createSpecificItem(renderer, { 256 * 11 + 20, window_height_px + 370 }, { 35, 35 }, true, false, TEXTURE_ASSET_ID::BLUEBERRY);

	// createSpecificItem(renderer, { 256 * 12 - 20, window_height_px + 175 }, { 35, 35 }, true, false, TEXTURE_ASSET_ID::BLUEBERRY);
	// createSpecificItem(renderer, { 256 * 12, window_height_px + 150 }, { 35, 35 }, true, false, TEXTURE_ASSET_ID::BLUEBERRY);
}

// Reset the world state to its initial state
void WorldSystem::restart_game() {
	// Debugging for memory/component leaks
	registry.list_all_components();
	printf("Restarting\n");

	// Reset the game speed
	current_speed = 1.f;


	// Remove all entities that we created
	// All that have a motion, we could also iterate over all bug, eagles, ... but that would be more cumbersome
	while (registry.levelElements.entities.size() > 0)
	    registry.remove_all_components_of(registry.levelElements.entities.back());

	// Debugging for memory/component leaks
	registry.list_all_components();

	registry.players.get(player).is_dead = false;
	registry.players.get(player).health = 10;

	// load level
	loadLevel(levels.forestLevel); // default level

}

void WorldSystem::transitionLevel(Level& level, vec2 startPosition) {
	// Debugging for memory/component leaks
	registry.list_all_components();
	printf("Transitioning\n");
	std::cout << level.levelFile << std::endl;

	Level targetLevel = level;

	// Remove all entities that we created
	// All that have a motion, we could also iterate over all bug, eagles, ... but that would be more cumbersome
	while (registry.levelElements.entities.size() > 0)
		registry.remove_all_components_of(registry.levelElements.entities.back());

	// Debugging for memory/component leaks
	registry.list_all_components();
	
	/*************************/
	// SWITCHING SCENE MUSIC
	// Mix_HaltMusic();

	// maybe don't need halt, just try loading new track and playing

	// Mix_FreeMusic(background_music);
	background_music = Mix_LoadMUS(audio_path(targetLevel.background_track).c_str());
	Mix_PlayMusic(background_music, -1);
	/************************/

	registry.motions.get(player).position = startPosition;
	registry.players.get(player).is_dead = false;

	// WE CAN DO LEVEL LOAD AND UNLOAD ANIMATIONS HERE IF YOU WANT
	Camera& cam = registry.cameras.components[0];
	Motion& playerMotion = registry.motions.get(player);
	cam.position = startPosition;
	cam.position[0] += (playerMotion.scale[0] / abs(playerMotion.scale[0])) * cam.offsetDist;
	cam.position[1] -= cam.offsetDist / 2;

	// load level
	loadLevel(targetLevel);
}

// Compute collisions between entities
void WorldSystem::handle_collisions() {
	// Loop over all collisions detected by the physics system
	auto& collisionsRegistry = registry.collisions;
	for (uint i = 0; i < collisionsRegistry.components.size(); i++) {
		// The entity and its collider
		Entity entity = collisionsRegistry.entities[i];
		Entity entity_other = collisionsRegistry.components[i].other;

		// For now, we are only interested in collisions that involve the chicken
		if (registry.players.has(entity)) {
			Player& playerComponent = registry.players.get(entity);

			if (registry.interactables.has(entity_other)) {
				int state = glfwGetKey(window, GLFW_KEY_E);
				if (state == GLFW_PRESS) {
					if (registry.items.has(entity_other)) {
						addToInventory(registry.items.get(entity_other));
						checkQuests();
					}
					if (registry.interactables.get(entity_other).disappears == true) {
						registry.stealth.emplace_with_duplicates(entity);
						registry.stealth.get(entity).timer = PLAYER_STEALTH_TIMER;
						registry.remove_all_components_of(entity_other); // does the entity need to be deleted somehow?
					}
					else if (registry.interactables.get(entity_other).changes == true) {
						registry.motions.get(entity_other).scale = { 20, 20 };
					}
				}
			}

			if (registry.transitions.has(entity_other)) {
				if (registry.interactables.has(entity_other)) {
					registry.drawHelps.emplace(entity_other);
					registry.drawHelps.get(entity_other).text = registry.interactables.get(entity_other).interactText;
					int state = glfwGetKey(window, GLFW_KEY_E);
					if (state == GLFW_PRESS) {
						Transition& transition = registry.transitions.get(entity_other);
						transitionLevel(transition.nextLevel, transition.nextPos);
					}
				}
				else {
					Transition& transition = registry.transitions.get(entity_other);
					transitionLevel(transition.nextLevel, transition.nextPos);
				}
				
			}

			// transitions
			// if (registry.transitions.has(entity_other)) {
			// 	if (registry.interactables.has(entity_other)) {

			// 		registry.drawHelps.emplace(entity_other);

			// 		int state = glfwGetKey(window, GLFW_KEY_E);
			// 		if (state == GLFW_PRESS) {
			// 			loadLevel(registry.transitions.get(entity_other).nextLocation);
			// 			registry.remove_all_components_of(entity_other);
			// 		}
			// 	}
			// }

			// Checking Player - Deadly collisions
			//if (registry.deadlys.has(entity_other) && !registry.stealth.has(entity)) { //for future stealth
			if (registry.deadlys.has(entity_other)) {
				if (!playerComponent.is_dead && !registry.invincibilityTimers.has(entity)) {
					Physics& physics = registry.physicsObjs.get(entity);
					physics.velocity.x = (physics.velocity.x > 0) ? -200: 200;
					playerComponent.hurt = true;
					registry.invincibilityTimers.insert(entity, InvincibilityTimer(1000, 5));
					playerComponent.health--;
					if (playerComponent.health <= 0) {
						if (!registry.deathTimers.has(entity)) {
							registry.deathTimers.emplace(entity);
							Mix_PlayChannel(-1, chicken_dead_sound, 0);
						}
						playerComponent.is_dead = true;
						registry.runAnimations.remove(entity);
						registry.jumpUpAnimations.remove(entity);
						registry.deathAnimations.insert(entity, DeathAnimation(13, 4));
						
					}
				}
				else {
					playerComponent.hurt = false;
				}
			}
			// Checking Player - Eatable collisions
			else if (registry.eatables.has(entity_other)) {
				if (!registry.deathTimers.has(entity)) {
					// chew, count points, and set the LightUp timer
					registry.remove_all_components_of(entity_other);
					Mix_PlayChannel(-1, chicken_eat_sound, 0);
					++points;
				}
			}
		}
		// checking enemy collisions with sword
		
		if (registry.deadlys.has(entity)) {
			if (registry.dmgTimers.has(entity_other)) {
				Deadly& enemy = registry.deadlys.get(entity);
				Physics& physics = registry.physicsObjs.get(entity);
				if (!registry.invincibilityTimers.has(entity)) {
					if (enemy.health > 0) {
						// decrement hp and knock back
						registry.invincibilityTimers.insert(entity, InvincibilityTimer(500, 5));
						physics.velocity.x = (physics.velocity.x > 0) ? -1000 : 1000;
						enemy.hurt = true;
						enemy.health--;
						// if enemy hp is 0 we delete it
						if (enemy.health <= 0) {
							registry.remove_all_components_of(entity);
						}
						std::cout << "Enemy health is currently: " << enemy.health << std::endl;
					}
				}
			}
		} 
	}

	// Remove all collisions from this simulation step
	registry.collisions.clear();
}

// Should the game be over ?
bool WorldSystem::is_over() const {
	return bool(glfwWindowShouldClose(window));
}

// On key callback
void WorldSystem::on_key(int key, int, int action, int mod) {
	//if (((key == GLFW_KEY_A || key == GLFW_KEY_LEFT) && action == GLFW_RELEASE) || 
	//	((key == GLFW_KEY_D || key == GLFW_KEY_RIGHT) && action == GLFW_RELEASE)) {
	//	std::cout << "stopped" << std::endl;
	//	registry.runAnimations.remove(player);
	//	registry.renderRequests.remove(player);
	//	registry.renderRequests.insert(
	//		player,
	//		{
	//			TEXTURE_ASSET_ID::PLAYER,
	//			EFFECT_ASSET_ID::TEXTURED,
	//			GEOMETRY_BUFFER_ID::SPRITE
	//		}
	//	);
	//}
	// QUIT GAME ON ESCAPE: NECESSARY FOR FULL SCREEN
	if (action == GLFW_REPEAT && key == GLFW_KEY_ESCAPE) {
		glfwSetWindowShouldClose(window, 1);
	}
	if (action == GLFW_RELEASE && key == GLFW_KEY_ESCAPE) {
		GameManager& gm = registry.gameManagers.components[0];
		if (gm.state == GAME_STATE::PLAY) {
			gm.state = GAME_STATE::PAUSE;
		}
		else {
			gm.state = GAME_STATE::PLAY;
		}
	}
	Mob& mob = registry.mobs.get(player);
	/////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Movement 
	/////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	if ((action == GLFW_PRESS || action == GLFW_REPEAT) && (key == GLFW_KEY_A || key == GLFW_KEY_LEFT)) {
		Player& playerCt = registry.players.get(player);
		playerCt.key_left = true;

		Motion motion = registry.motions.get(player);
		/*
		if (!registry.runAnimations.has(player) && !mob.falling && !mob.inAir && !playerCt.is_dead) {
			registry.runAnimations.insert(player, RunAnimation(10, 0));
		}
		*/
		/*
		if (registry.motions.has(player) && !registry.deathTimers.has(player)) {
			Motion& motion = registry.motions.get(player);
			motion.velocity.x = -motion.speed;
			motion.scale = abs(motion.scale) * -1.f;
			motion.applyAirDrag = false;
			motion.applyGroundDrag = false;
			motion.moving = true;
			if (motion.dashLeftCounter_ms > 0) {
				motion.dashLeftTest = true;
			}
			else {
				motion.dashLeftCounter_ms = 500.f;
				motion.dashLeftTest = false;
			}
		}
		*/

	}

	if (action == GLFW_RELEASE && (key == GLFW_KEY_A || key == GLFW_KEY_LEFT)) {
		Player& playerCt = registry.players.get(player);
		playerCt.key_left = false;
		//std::cout << "stopped" << std::endl;
 		registry.runAnimations.remove(player);
		registry.renderRequests.remove(player);
		registry.renderRequests.insert(
			player,
			{
				TEXTURE_ASSET_ID::PLAYER,
				EFFECT_ASSET_ID::TEXTURED,
				GEOMETRY_BUFFER_ID::SPRITE
			}
		);
		/*
		if (registry.motions.has(player) && !registry.deathTimers.has(player)) {
			Motion& motion = registry.motions.get(player);
			motion.moving = false;

			//if (motion.counter_ms <= 0) {
				if (motion.inAir) {
					motion.applyAirDrag = true;
				}
				else {
					motion.applyGroundDrag = true;
					motion.dashLeftTest = false;
				}
			//}
		}
		*/
	}

	
	if (action == GLFW_PRESS && (key == GLFW_KEY_D || key == GLFW_KEY_RIGHT)) {
		Player& playerCt = registry.players.get(player);
		playerCt.key_right = true;
		Motion motion = registry.motions.get(player);
		/*
		if (!registry.runAnimations.has(player) && !mob.falling && !mob.inAir && !playerCt.is_dead) {
			registry.runAnimations.insert(player, RunAnimation(10, 0));
		}
		
		if (registry.motions.has(player) && !registry.deathTimers.has(player)) {
			Motion& motion = registry.motions.get(player);
			motion.velocity.x = motion.speed;
			motion.scale = abs(motion.scale);
			motion.applyAirDrag = false;
			motion.applyGroundDrag = false;
			motion.moving = true;
		
			if (motion.dashRightCounter_ms > 0) {
				motion.dashRightTest = true;
			}
			else {
				motion.dashRightCounter_ms = 500.f;
				motion.dashRightTest = false;
			}
		}
		*/
	}

	if (action == GLFW_RELEASE && (key == GLFW_KEY_D || key == GLFW_KEY_RIGHT)) {
		Player& playerCt = registry.players.get(player);
		playerCt.key_right = false;
		registry.runAnimations.remove(player);
		registry.renderRequests.remove(player);
		registry.renderRequests.insert(
			player,
			{
				TEXTURE_ASSET_ID::PLAYER,
				EFFECT_ASSET_ID::TEXTURED,
				GEOMETRY_BUFFER_ID::SPRITE
			}
		);
		/*
		if (registry.motions.has(player) && !registry.deathTimers.has(player)) {
			Motion& motion = registry.motions.get(player);
			motion.moving = false;
			//if (motion.counter_ms <= 0) {
				if (motion.inAir) {
					motion.applyAirDrag = true;
				}
				else {
					motion.applyGroundDrag = true;
					motion.dashRightTest = false;
				}
			//}
		}
		*/
	}

	if (action == GLFW_PRESS && (key == GLFW_KEY_SPACE || key == GLFW_KEY_W || key == GLFW_KEY_UP)) {
		if (registry.motions.has(player) && !registry.deathTimers.has(player)) {
			Motion& motion = registry.motions.get(player);
			Player& playerComp = registry.players.get(player);
			playerComp.key_jump = true;
			/*
			if (!mob.inAir && mob.jumpHeld) {
				if (!registry.jumpUpAnimations.has(player)) {
					registry.runAnimations.remove(player);
					registry.jumpUpAnimations.insert(player, JumpUpAnimation(5, 2));
				}
				motion.velocity.y = ;
				mob.fastFall = false;
				mob.goingUp = true;
			}
			*/
		}
	}

	if (action == GLFW_RELEASE && (key == GLFW_KEY_SPACE || key == GLFW_KEY_W || key == GLFW_KEY_UP)) {
		if (registry.motions.has(player) && !registry.deathTimers.has(player)) {
			Player& playerComp = registry.players.get(player);
			playerComp.key_jump = false;
			//mob.goingUp = false;
		}
	}

	if (action == GLFW_PRESS && (key == GLFW_KEY_DOWN || key == GLFW_KEY_S)) {
		if (registry.motions.has(player) && !registry.deathTimers.has(player)) {
			Motion& motion = registry.motions.get(player);
			//mob.fastFall = true;
			Player& playerComp = registry.players.get(player);
			playerComp.key_down = true;
		}
	}

	if (action == GLFW_RELEASE && (key == GLFW_KEY_DOWN || key == GLFW_KEY_S)) {
		if (registry.motions.has(player) && !registry.deathTimers.has(player)) {
			Player& playerComp = registry.players.get(player);
			playerComp.key_down = true;
		}
	}
	// player attacking
	if (action == GLFW_RELEASE && key == GLFW_KEY_Z) {
		if (registry.motions.has(player) && !registry.dmgTimers.has(player)) {
			if (registry.dmgTimers.entities.size() == 0) {
				Motion motion = registry.motions.get(player);
				if (!registry.attackAnimations.has(player)) {
					registry.attackAnimations.insert(player, AttackAnimation(11, 5, 5));
					createDamage(renderer, { motion.position.x + (motion.scale.x / 2.0), motion.position.y }, { 60, 30 });
				}
			}
		}
	}

	/*
	// transitions
	if (action == GLFW_PRESS && key == GLFW_KEY_E) {
		auto& collisionsRegistry = registry.collisions;
		for (uint i = 0; i < collisionsRegistry.components.size(); i++) {
			// The entity and its collider
			Entity entity = collisionsRegistry.entities[i];
			Entity entity_other = collisionsRegistry.components[i].other;

			// For now, we are only interested in collisions that involve the chicken
			if (registry.players.has(entity)) {
				// transitions
				if (registry.transitions.has(entity_other)) {
					if (registry.interactables.has(entity_other)) {
						//RenderSystem::renderText("fps: " + frames_string, window_width_px - 200, window_height_px - 50, 0.8f, glm::vec3(1.0f, 1.0f, 1.0f), glm::mat4(1.0f));
							loadLevel(registry.transitions.get(entity_other).nextLocation);
							registry.remove_all_components_of(entity_other);
					}
				}
			}
		}
	}*/

	// Resetting game
	if (action == GLFW_RELEASE && key == GLFW_KEY_R) {
		int w, h;
		glfwGetWindowSize(window, &w, &h);

        restart_game();
	}

	// Debugging
	if (key == GLFW_KEY_APOSTROPHE && action == GLFW_PRESS) {
		debugging.in_debug_mode = !debugging.in_debug_mode;
	}
  
  // toggle fps
	if (action == GLFW_RELEASE && key == GLFW_KEY_F) {
		fps.show_fps = !fps.show_fps;
  }

	// Control the current speed with `<` `>`
	if (action == GLFW_RELEASE && (mod & GLFW_MOD_SHIFT) && key == GLFW_KEY_COMMA) {
		current_speed -= 0.1f;
		printf("Current speed = %f\n", current_speed);
	}
	if (action == GLFW_RELEASE && (mod & GLFW_MOD_SHIFT) && key == GLFW_KEY_PERIOD) {
		current_speed += 0.1f;
		printf("Current speed = %f\n", current_speed);
	}
	current_speed = fmax(0.f, current_speed);

	Camera& camera = registry.cameras.components[0];

	if ((action == GLFW_RELEASE || action == GLFW_REPEAT) && (mod & GLFW_MOD_SHIFT) && key == GLFW_KEY_EQUAL) {
		camera.zoom -= 0.05f;
	}
	if ((action == GLFW_RELEASE || action == GLFW_REPEAT) && (mod & GLFW_MOD_SHIFT) && key == GLFW_KEY_MINUS) {
		camera.zoom += 0.05f;
	}
	camera.zoom = fmax(0.7f, camera.zoom);
	camera.zoom = fmin(1.3f, camera.zoom);
}

void WorldSystem::on_mouse_move(vec2 mouse_position) {
	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	// TODO A1: HANDLE CHICKEN ROTATION HERE
	// xpos and ypos are relative to the top-left of the window, the chicken's
	// default facing direction is (1, 0)
	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!

	(vec2)mouse_position; // dummy to avoid compiler warning
}
