#pragma once
#include "common.hpp"
#include <vector>
#include <unordered_map>
#include <string>
#include "../ext/stb_image/stb_image.h"
#include <map>

enum class TEXTURE_ASSET_ID;
enum class ENEMY_TYPE_ID;
enum class ENEMY_STATE_ID;
enum class PLAYER_STATE_ID;
const float ENEMY_ALERT_TIMER = 3000;
const float PLAYER_STEALTH_TIMER = 10000;

enum class GAME_STATE {
	MENU = 0,
	PLAY = MENU + 1,
	PAUSE = PLAY + 1,
	END = PAUSE + 1,
	STATE_COUNT = END + 1,
};
const int state_count = (int) GAME_STATE::STATE_COUNT;

struct GameManager
{
	GAME_STATE state;
};

// Player component
struct Player
{
	bool key_right, key_left, key_jump, key_down;
	bool is_dead = false;
	bool is_falling = false;
	int health = 10;
	bool hurt = false;
	bool is_up = false;
};

struct Stealth
{
	float timer = 0;
};

// Enemy Component
struct Deadly
{
	ENEMY_TYPE_ID type;
	ENEMY_STATE_ID state;
	float aggroDistance;
	float chaseTimer = 0;
	float alertTimer = 0;
	vec2 patrolPosition; //Position where deadly will patrol back and forth from (x-30 <= patrolPosition <= x+30)
	int health = 3;
	bool hurt = false;
};
 

struct Eatable
{

};

struct Camera
{
	vec2 targetPosition = { 0.f, 0.f };
	vec2 position = { 0.f, 0.f };
	vec2 dims = { 1280, 720 };
	float zoom = 1.0;
	float defaultZoom = 1.0;
	float interpSpeed = 0.03;
	float offsetDist = 196.f;

	vec2 bounds = { window_width_px, window_height_px };
};

struct CameraTether
{
	vec2 position;
	vec2 bounds;
	float zoom;
};

// all things that the player can platform with or collide on
struct Solid
{
	vec2 position = { 0, 0 };
	bool topFaceOnly = false;
};

struct InvincibilityTimer {
	float invinc_counter_ms;
	float flash_counter_ms;
	float flash_count;
	bool flash = true;
	int num_flash;
	int curr_flash_count = 0;

	InvincibilityTimer(float invinc_counter, int num_flashes) {
		this->invinc_counter_ms = invinc_counter;
		this->flash_counter_ms = invinc_counter / num_flashes;
		this->flash_count = invinc_counter / num_flashes;
		this->num_flash = num_flashes;
	}
};

struct AttackAnimation {
	int numFrames;
	float frameSpeed = (1.f / 24.f) * 1000.f;
	float currTime = 0.f;
	int currentFrame = 0;
	int runFrameVectorIndex;
	int frameToRenderSwordMesh;

	AttackAnimation(int numFrames, int index, int frameToRenderSwordMesh) {
		this->numFrames = numFrames;
		this->runFrameVectorIndex = index;
		this->frameToRenderSwordMesh = frameToRenderSwordMesh;
	};
};

struct AttackUpAnimation {
	int numFrames;
	float frameSpeed = (1.f / 24.f) * 1000.f;
	float currTime = 0.f;
	int currentFrame = 0;
	int runFrameVectorIndex;
	int frameToRenderSwordMesh;

	AttackUpAnimation(int numFrames, int index, int frameToRenderSwordMesh) {
		this->numFrames = numFrames;
		this->runFrameVectorIndex = index;
		this->frameToRenderSwordMesh = frameToRenderSwordMesh;
	};
};

// invisible things that show up only in debug mode
struct Invisible
{

};

// things the player can interact with upon keypress
struct Interactable {
	bool disappears = true;
	bool changes = false;
	std::string interactText = "E to interact";
};

enum class ITEM {
	NO_ITEM = 0,
	APPLE = NO_ITEM + 1,
	ROPE = APPLE + 1,
	ITEM_COUNT = ROPE + 1,
};
const int item_count = (int) ITEM::ITEM_COUNT;

struct Item {
	ITEM item_id;
};

// All elements with gravity will fall
struct Gravity {
	float grav = 9.8f * 256;
};

struct Physics {
	vec2 velocity = { 0.f, 0.f };
	vec2 targetVelocity = { 0.f, 0.f };
	bool inAir = false;
	float airDrag = 0.002;
	float groundDrag = 0.05;
};

// Define animator parameters
struct RunAnimation {
	int numFrames;
	float frameSpeed = (1.f / 20.f) * 1000.f;
	float currTime = 0.f;
	int currentFrame = 0;
	int runFrameVectorIndex;
	RunAnimation(int numFrames, int index) {
		this->numFrames = numFrames;
		this->runFrameVectorIndex = index;
	};
};

struct JumpUpAnimation {
	int numFrames;
	float frameSpeed = (1.f / 24.f) * 1000.f;
	float currTime = 0.f;
	int currentFrame = 0;
	int runFrameVectorIndex;
	JumpUpAnimation(int numFrames, int index) {
		this->numFrames = numFrames;
		this->runFrameVectorIndex = index;
	};
};

struct DeathAnimation {
	int numFrames;
	float frameSpeed = (1.f / 24.f) * 1000.f;
	float currTime = 0.f;
	int currentFrame = 0;
	int runFrameVectorIndex;
	DeathAnimation(int numFrames, int index) {
		this->numFrames = numFrames;
		this->runFrameVectorIndex = index;
	};
};


struct SlashAnimation {
	int numFrames;
	float frameSpeed = (1.f / 24.f) * 1000.f;
	float currTime = 0.f;
	int currentFrame = 0;
	int runFrameVectorIndex;
	SlashAnimation(int numFrames, int index) {
		this->numFrames = numFrames;
		this->runFrameVectorIndex = index;
	};
};

// any entity with motion and can move (enemies, NPC, player)
struct Mob {

	float moveSpeed;
	float jumpSpeed;
	float hurtSpeed;


	/*
	vec2 targetVelocity = { 0, 0 };


	
	float fastFallMultiplier = 600.f;
	float fallMultiplier = 18.f;
	float lowJumpMultiplier = 10.f;
	float highJumpMultiplier = 7.f;
	float xFloorDrag = 0.7f;
	float xAirDrag = 0.7f;
	float dashMultiplier = 2.5f;
	float maxSpeed = 512.f;

	float dashLeftCounter_ms = 0.f;
	float dashRightCounter_ms = 0.f;

	bool applyGroundDrag = false;
	bool applyAirDrag = false;
	bool goingUp = false;
	bool fastFall = false;
	bool dashLeftTest = false;
	bool dashRightTest = false;
	bool moving = false;
	bool jumpHeld = false;

	bool falling = false;
	bool on_solid = true;
	float testVar = 0;
	*/

};

// All data relevant to the shape and motion of entities
struct Motion {
	vec2 position = { 0, 0 };
	float angle = 0;
	vec2 direction = { 0, 0 };
	vec2 scale = { 10, 10 };
};

// Stucture to store collision information
struct Collision
{
	// Note, the first object is stored in the ECS container.entities
	Entity other; // the second object involved in the collision
	Collision(Entity& other) { this->other = other; };
};

// Data structure for toggling debug mode
struct Debug {
	bool in_debug_mode = 0;
	bool in_freeze_mode = 0;
};
extern Debug debugging;

struct FPS {
	bool show_fps = 0;
};
extern FPS fps;

struct drawHelp {

	std::string text = "";
};

struct drawInitial {
	float x = 0;
	float y = 0;
};

// Sets the brightness of the screen
struct ScreenState
{
	float darken_screen_factor = -1;
};

// A struct to refer to debugging graphics in the ECS
struct DebugComponent
{
	// Note, an empty struct has size 1
};

// A timer that will be associated to dying chicken
struct DeathTimer
{
	float counter_ms = 3000;
};

// Single Vertex Buffer element for non-textured meshes (coloured.vs.glsl & chicken.vs.glsl)
struct ColoredVertex
{
	vec3 position;
	vec3 color;
};

// Single Vertex Buffer element for textured sprites (textured.vs.glsl)
struct TexturedVertex
{
	vec3 position;
	vec2 texcoord;
};

// Mesh datastructure for storing vertex and index buffers
struct Mesh
{
	static bool loadFromOBJFile(std::string obj_path, std::vector<ColoredVertex>& out_vertices, std::vector<uint16_t>& out_vertex_indices, vec2& out_size);
	vec2 original_size = {1,1};
	std::vector<ColoredVertex> vertices;
	std::vector<uint16_t> vertex_indices;
};

struct Collider
{
	/*

	NOTES ON THE COLLIDER:
	- the hull is convex, and the vertices are in counter-clockwise order
	- collisions will compose implicit equations based on this
	- any object with motion must also have a collider component

	*/
	static std::vector<vec2> getConvexHull(Mesh mesh);
	static std::vector<vec2> getSquareHull(Motion motion);
	std::vector<vec2> hull; // this is the convex hull that constitutes the shape that the collider will interact with
	std::vector<vec2> workingHull;
};

struct DamageTimer {
	float counter_ms = 350;
};

struct DrawEnemyHP {

};

// QUESTS
struct QuestManager {
	// component that is held by the player?
	int inventory[item_count] = { 0 };
	std::vector<int> openQuests = { 0 };
	std::vector<int> completedQuests;
};

enum class QUEST_STAGE {
	START = 0,
	DURING = 1,
	END = 2,
};

struct Quest {
	std::string name = "";
	QUEST_STAGE stage = QUEST_STAGE::START;
	std::map<ITEM, int> itemRequirements; // key items and how many of each
	std::vector<int> childQuests;
};

// ALL DATA PERTAINING TO LEVELS

struct Background {
	vec2 initPos = { 0.f, 0.f };
	vec2 position;
	vec2 scale;
	TEXTURE_ASSET_ID asset;
	float dist = .9f;
};

struct BackgroundDecoration {

};

struct ForegroundDecoration {

};

struct BackLevelObj {

};

struct ForeLevelObj {

};

struct WorldUI {

};

struct LevelElement {
	// so we can create a registry for level elements that get deleted on level reset
};

// data stored in a level to create the transitions on load
struct TransitionData {
	int levelIndex;
	vec2 nextPos;
	vec2 createPosition;
	vec2 scale;
	bool needsInteract;
};

// not a component in the same way that the other components are
struct Level {
	std::string levelFile;
	vec2 startPos; // not used with level transitions, but can be used to starting the world or respawning on save
	std::vector<Background> backgrounds; // include them in reverse render order: last background gets rendered first
	std::vector<TransitionData> doors;
	std::string background_track;
};

// component used in game
struct Transition {
	// std::string nextLocation = "";
	// std::string appearsIn = "";
	// vec2 scale;
	Level nextLevel;
	vec2 nextPos = { 0, 0 };
	bool needsInteract;
};

/**
 * The following enumerators represent global identifiers refering to graphic
 * assets. For example TEXTURE_ASSET_ID are the identifiers of each texture
 * currently supported by the system.
 *
 * So, instead of referring to a game asset directly, the game logic just
 * uses these enumerators and the RenderRequest struct to inform the renderer
 * how to structure the next draw command.
 *
 * There are 2 reasons for this:
 *
 * First, game assets such as textures and meshes are large and should not be
 * copied around as this wastes memory and runtime. Thus separating the data
 * from its representation makes the system faster.
 *
 * Second, it is good practice to decouple the game logic from the render logic.
 * Imagine, for example, changing from OpenGL to Vulkan, if the game logic
 * depends on OpenGL semantics it will be much harder to do the switch than if
 * the renderer encapsulates all asset data and the game logic is agnostic to it.
 *
 * The final value in each enumeration is both a way to keep track of how many
 * enums there are, and as a default value to represent uninitialized fields.
 */

enum class TEXTURE_ASSET_ID {
	BG_FOREST_1_0 = 0,
	BG_FOREST_1_1 = BG_FOREST_1_0 + 1,
	BG_FOREST_1_2 = BG_FOREST_1_1 + 1,
	BG_FOREST_1_3 = BG_FOREST_1_2 + 1,

	EAGLE = BG_FOREST_1_3 + 1,
	PLAYER = EAGLE + 1,
	ENEMY = PLAYER + 1,
	SOLID = ENEMY + 1,
	GRASS = SOLID + 1,
	ITEM = GRASS + 1,
	DOOR = ITEM + 1,
	PLAYER_RUN_1 = DOOR + 1,
	PLAYER_RUN_2 = PLAYER_RUN_1 + 1,
	PLAYER_RUN_3 = PLAYER_RUN_2 + 1,
	PLAYER_RUN_4 = PLAYER_RUN_3 + 1,
	PLAYER_RUN_5 = PLAYER_RUN_4 + 1,
	PLAYER_RUN_6 = PLAYER_RUN_5 + 1,
	PLAYER_RUN_7 = PLAYER_RUN_6 + 1,
	PLAYER_RUN_8 = PLAYER_RUN_7 + 1,
	PLAYER_RUN_9 = PLAYER_RUN_8 + 1,
	PLAYER_RUN_10 = PLAYER_RUN_9 + 1,

	EVIL_TREE_RUN_1 = PLAYER_RUN_10 + 1,
	EVIL_TREE_RUN_2 = EVIL_TREE_RUN_1 + 1,
	EVIL_TREE_RUN_3 = EVIL_TREE_RUN_2 + 1,
	EVIL_TREE_RUN_4 = EVIL_TREE_RUN_3 + 1,
	EVIL_TREE_RUN_5 = EVIL_TREE_RUN_4 + 1,
	EVIL_TREE_RUN_6 = EVIL_TREE_RUN_5 + 1,
	EVIL_TREE_RUN_7 = EVIL_TREE_RUN_6 + 1,
	EVIL_TREE_RUN_8 = EVIL_TREE_RUN_7 + 1,

	PLAYER_JUMP_UP_1 = EVIL_TREE_RUN_8 + 1,
	PLAYER_JUMP_UP_2 = PLAYER_JUMP_UP_1 + 1,
	PLAYER_JUMP_UP_3 = PLAYER_JUMP_UP_2 + 1,
	PLAYER_JUMP_UP_4 = PLAYER_JUMP_UP_3 + 1,
	PLAYER_JUMP_UP_5 = PLAYER_JUMP_UP_4 + 1,
	PLAYER_FALL_1 = PLAYER_JUMP_UP_5 + 1,
	PLAYER_FALL_2 = PLAYER_FALL_1 + 1,
	PLAYER_FALL_3 = PLAYER_FALL_2 + 1,
	PLAYER_FALL_4 = PLAYER_FALL_3 + 1,
	PLAYER_FALL_5 = PLAYER_FALL_4 + 1,

	APPLE = PLAYER_FALL_5 + 1,
	BLUEBERRY = APPLE + 1,

	BREAKABLE_BOX = BLUEBERRY + 1,

	PLAYER_DEATH_1 = BREAKABLE_BOX + 1,
	PLAYER_DEATH_2 = PLAYER_DEATH_1 + 1,
	PLAYER_DEATH_3 = PLAYER_DEATH_2 + 1,
	PLAYER_DEATH_4 = PLAYER_DEATH_3 + 1,
	PLAYER_DEATH_5 = PLAYER_DEATH_4 + 1,
	PLAYER_DEATH_6 = PLAYER_DEATH_5 + 1,
	PLAYER_DEATH_7 = PLAYER_DEATH_6 + 1,
	PLAYER_DEATH_8 = PLAYER_DEATH_7 + 1,
	PLAYER_DEATH_9 = PLAYER_DEATH_8 + 1,
	PLAYER_DEATH_10 = PLAYER_DEATH_9 + 1,
	PLAYER_DEATH_11 = PLAYER_DEATH_10 + 1,
	PLAYER_DEATH_12 = PLAYER_DEATH_11 + 1,
	PLAYER_DEATH_13 = PLAYER_DEATH_12 + 1,

	PLAYER_ATTACK_1 = PLAYER_DEATH_13 + 1,
	PLAYER_ATTACK_2 = PLAYER_ATTACK_1 + 1,
	PLAYER_ATTACK_3 = PLAYER_ATTACK_2 + 1,
	PLAYER_ATTACK_4 = PLAYER_ATTACK_3 + 1,
	PLAYER_ATTACK_5 = PLAYER_ATTACK_4 + 1,
	PLAYER_ATTACK_6 = PLAYER_ATTACK_5 + 1,
	PLAYER_ATTACK_7 = PLAYER_ATTACK_6 + 1,
	PLAYER_ATTACK_8 = PLAYER_ATTACK_7 + 1,
	PLAYER_ATTACK_9 = PLAYER_ATTACK_8 + 1,

	PLAYER_ATTACK_UP_1 = PLAYER_ATTACK_9 + 1,
	PLAYER_ATTACK_UP_2 = PLAYER_ATTACK_UP_1 + 1,
	PLAYER_ATTACK_UP_3 = PLAYER_ATTACK_UP_2 + 1,
	PLAYER_ATTACK_UP_4 = PLAYER_ATTACK_UP_3 + 1,
	PLAYER_ATTACK_UP_5 = PLAYER_ATTACK_UP_4 + 1,
	PLAYER_ATTACK_UP_6 = PLAYER_ATTACK_UP_5 + 1,
	PLAYER_ATTACK_UP_7 = PLAYER_ATTACK_UP_6 + 1,

	SLASH_1 = PLAYER_ATTACK_UP_7 + 1,
	SLASH_2 = SLASH_1 + 1,
	SLASH_3 = SLASH_2 + 1,
	SLASH_4 = SLASH_3 + 1,
	SLASH_5 = SLASH_4 + 1,

	TEXTURE_COUNT = SLASH_5 + 1,
};
const int texture_count = (int)TEXTURE_ASSET_ID::TEXTURE_COUNT;

const std::vector<TEXTURE_ASSET_ID> playerRunFrames {
		TEXTURE_ASSET_ID::PLAYER_RUN_1,
		TEXTURE_ASSET_ID::PLAYER_RUN_2,
		TEXTURE_ASSET_ID::PLAYER_RUN_3,
		TEXTURE_ASSET_ID::PLAYER_RUN_4,
		TEXTURE_ASSET_ID::PLAYER_RUN_5,
		TEXTURE_ASSET_ID::PLAYER_RUN_6,
		TEXTURE_ASSET_ID::PLAYER_RUN_7,
		TEXTURE_ASSET_ID::PLAYER_RUN_8,
		TEXTURE_ASSET_ID::PLAYER_RUN_9,
		TEXTURE_ASSET_ID::PLAYER_RUN_10 };

const std::vector<TEXTURE_ASSET_ID> evilTreeRunFrames{
		TEXTURE_ASSET_ID::EVIL_TREE_RUN_1,
		TEXTURE_ASSET_ID::EVIL_TREE_RUN_2,
		TEXTURE_ASSET_ID::EVIL_TREE_RUN_3,
		TEXTURE_ASSET_ID::EVIL_TREE_RUN_4,
		TEXTURE_ASSET_ID::EVIL_TREE_RUN_5,
		TEXTURE_ASSET_ID::EVIL_TREE_RUN_6,
		TEXTURE_ASSET_ID::EVIL_TREE_RUN_7,
		TEXTURE_ASSET_ID::EVIL_TREE_RUN_8 };

const std::vector<TEXTURE_ASSET_ID> playerJumpUpFrames{
	TEXTURE_ASSET_ID::PLAYER_JUMP_UP_1,
	TEXTURE_ASSET_ID::PLAYER_JUMP_UP_2,
	TEXTURE_ASSET_ID::PLAYER_JUMP_UP_3,
	TEXTURE_ASSET_ID::PLAYER_JUMP_UP_4,
	TEXTURE_ASSET_ID::PLAYER_JUMP_UP_5
};

const std::vector<TEXTURE_ASSET_ID> playerFallFrames{
	TEXTURE_ASSET_ID::PLAYER_FALL_1,
	TEXTURE_ASSET_ID::PLAYER_FALL_2,
	TEXTURE_ASSET_ID::PLAYER_FALL_3,
	TEXTURE_ASSET_ID::PLAYER_FALL_4,
	TEXTURE_ASSET_ID::PLAYER_FALL_5
};

const std::vector<TEXTURE_ASSET_ID> playerDeathFrames{
	TEXTURE_ASSET_ID::PLAYER_DEATH_1,
	TEXTURE_ASSET_ID::PLAYER_DEATH_2,
	TEXTURE_ASSET_ID::PLAYER_DEATH_3,
	TEXTURE_ASSET_ID::PLAYER_DEATH_4,
	TEXTURE_ASSET_ID::PLAYER_DEATH_5,
	TEXTURE_ASSET_ID::PLAYER_DEATH_6,
	TEXTURE_ASSET_ID::PLAYER_DEATH_7,
	TEXTURE_ASSET_ID::PLAYER_DEATH_8,
	TEXTURE_ASSET_ID::PLAYER_DEATH_9,
	TEXTURE_ASSET_ID::PLAYER_DEATH_10,
	TEXTURE_ASSET_ID::PLAYER_DEATH_11,
	TEXTURE_ASSET_ID::PLAYER_DEATH_12,
	TEXTURE_ASSET_ID::PLAYER_DEATH_13
};

const std::vector<TEXTURE_ASSET_ID> playerAttackFrames{
	TEXTURE_ASSET_ID::PLAYER_ATTACK_1,
	TEXTURE_ASSET_ID::PLAYER_ATTACK_2,
	TEXTURE_ASSET_ID::PLAYER_ATTACK_3,
	TEXTURE_ASSET_ID::PLAYER_ATTACK_4,
	TEXTURE_ASSET_ID::PLAYER_ATTACK_5,
	TEXTURE_ASSET_ID::PLAYER_ATTACK_6,
	TEXTURE_ASSET_ID::PLAYER_ATTACK_7,
	TEXTURE_ASSET_ID::PLAYER_ATTACK_8,
	TEXTURE_ASSET_ID::PLAYER_ATTACK_9,
};

const std::vector<TEXTURE_ASSET_ID> playerAttackUpFrames{
	TEXTURE_ASSET_ID::PLAYER_ATTACK_UP_1,
	TEXTURE_ASSET_ID::PLAYER_ATTACK_UP_2,
	TEXTURE_ASSET_ID::PLAYER_ATTACK_UP_3,
	TEXTURE_ASSET_ID::PLAYER_ATTACK_UP_4,
	TEXTURE_ASSET_ID::PLAYER_ATTACK_UP_5,
	TEXTURE_ASSET_ID::PLAYER_ATTACK_UP_6,
	TEXTURE_ASSET_ID::PLAYER_ATTACK_UP_7
};

const std::vector<TEXTURE_ASSET_ID> attackSlashFrames{
	TEXTURE_ASSET_ID::SLASH_1,
	TEXTURE_ASSET_ID::SLASH_2,
	TEXTURE_ASSET_ID::SLASH_3,
	TEXTURE_ASSET_ID::SLASH_4,
	TEXTURE_ASSET_ID::SLASH_5
};

const std::vector< std::vector<TEXTURE_ASSET_ID>> allEntityRunFrameVectors{
	//when initializing a RunAnimation component for an entity, make sure the vector number corresponds
	// to the index here
	playerRunFrames,
	evilTreeRunFrames,
	playerJumpUpFrames,
	playerFallFrames,
	playerDeathFrames,
	playerAttackFrames,
	playerAttackUpFrames,
	attackSlashFrames
};

enum class EFFECT_ASSET_ID {
	COLOURED = 0,
	EGG = COLOURED + 1,
	CHICKEN = EGG + 1,
	TEXTURED = CHICKEN + 1,
	WIND = TEXTURED + 1,
	WIND_GRASS = WIND + 1,
	EFFECT_COUNT = WIND_GRASS + 1
};
const int effect_count = (int)EFFECT_ASSET_ID::EFFECT_COUNT;

enum class GEOMETRY_BUFFER_ID {
	PLAYER = 0,
	SPRITE = PLAYER + 1,
	EGG = SPRITE + 1,
	DEBUG_LINE = EGG + 1,
	SCREEN_TRIANGLE = DEBUG_LINE + 1,
	GEOMETRY_COUNT = SCREEN_TRIANGLE + 1
};
const int geometry_count = (int)GEOMETRY_BUFFER_ID::GEOMETRY_COUNT;

enum class PLAYER_STATE_ID {
	IDLE = 0,
	HIDING = 1,
	PLAYER_COUNT = HIDING + 1
};
const int player_state_count = (int)PLAYER_STATE_ID::PLAYER_COUNT;

enum class ENEMY_TYPE_ID {
	TREE = 0,
	ENEMY_TYPE_COUNT = TREE + 1
};
const int enemy_type_count = (int)ENEMY_TYPE_ID::ENEMY_TYPE_COUNT;

enum class ENEMY_STATE_ID {
	IDLE = 0,
	ALERT = 1,
	CHASE = 2,
	ENEMY_COUNT = CHASE + 1
};
const int enemy_state_count = (int)ENEMY_STATE_ID::ENEMY_COUNT;

struct RenderRequest {
	TEXTURE_ASSET_ID used_texture = TEXTURE_ASSET_ID::TEXTURE_COUNT;
	EFFECT_ASSET_ID used_effect = EFFECT_ASSET_ID::EFFECT_COUNT;
	GEOMETRY_BUFFER_ID used_geometry = GEOMETRY_BUFFER_ID::GEOMETRY_COUNT;
	bool rendered = false;
};

/***********************************************/
// NOTE: KEEP THIS IN SYNC WITH THE push_back order of the previous
enum class LEVEL_INDEX {
	CABIN = 0,
	FOREST = CABIN + 1,
	LEVEL_COUNT = FOREST + 1,
};
const int level_count = (int) LEVEL_INDEX::LEVEL_COUNT;

/**************/
class LevelRegistry {

private:
	static Background defineBackground(
		vec2 pos, 
		vec2 scale, 
		TEXTURE_ASSET_ID asset, 
		float parallax_dist
	) {
		Background back = Background();
		back.initPos = pos;
		back.position = pos;
		back.scale = scale;
		back.asset = asset;
		back.dist = parallax_dist;
		return back;
	}

	static TransitionData defineTransition(
		vec2 createPos, 
		vec2 scale, 
		vec2 toPos, 
		LEVEL_INDEX toLevel, 
		bool interact
	) {
		TransitionData t = TransitionData();
		t.levelIndex = (int) toLevel;
		t.createPosition = createPos;
		t.nextPos = toPos;
		t.scale = scale;
		t.needsInteract = interact;
		return t;
	}

	void initForest_1() {
		forestLevel.levelFile = "forest.txt";
		forestLevel.startPos = { 256., 1088.};

		// define backgrounds
		Background farBack = defineBackground(
			vec2(5748., 596.),
			vec2(1.004 * 11520., 1.004 * 1216.),
			TEXTURE_ASSET_ID::BG_FOREST_1_3,
			0.8f
		);
		Background midBack = defineBackground(
			vec2(5748., 596.),
			vec2(1.004 * 11520., 1.004 * 1216.),
			TEXTURE_ASSET_ID::BG_FOREST_1_2,
			0.5f
		);
		Background closeBack = defineBackground(
			vec2(5748., 596.),
			vec2(1.004 * 11520., 1.004 * 1216.),
			TEXTURE_ASSET_ID::BG_FOREST_1_1,
			0.2f
		);
		Background foreground = defineBackground(
			vec2(5748., 596.),
			vec2(1.004 * 11520., 1.004 * 1216.),
			TEXTURE_ASSET_ID::BG_FOREST_1_0,
			0.0f
		);

		forestLevel.backgrounds.push_back(farBack);
		forestLevel.backgrounds.push_back(midBack);
		forestLevel.backgrounds.push_back(closeBack);
		forestLevel.backgrounds.push_back(foreground);

		// define transitions
		TransitionData toCabin = defineTransition(
			{ 500, 1088 },
			{ 64., 128. },
			{ 256, 628 },
			LEVEL_INDEX::CABIN,
			true
		);

		forestLevel.doors.push_back(toCabin);

		// define music
		forestLevel.background_track = "BEGINNINGS.wav";
	}

	void initCabin() {
		cabinLevel.startPos = {256., 628.};
		cabinLevel.levelFile = "level1.txt";

		// define backgrounds

		// define transitions
		TransitionData toForest = defineTransition(
			{ 512., 634. },
			{ 64., 128. },
			{ 256., 1066. },
			LEVEL_INDEX::FOREST,
			true
		);

		cabinLevel.doors.push_back(toForest);

		// define music
		cabinLevel.background_track = "music.wav";
	}

	void initLevels() {
		initForest_1();
		initCabin();
	}

public:
	std::vector<Level*> level_list;

	Level forestLevel = Level();
	Level cabinLevel = Level();

	LevelRegistry() {
		level_list.push_back(&cabinLevel);
		level_list.push_back(&forestLevel);

		initLevels();
	}

};
/***********************************************/


/***********************************************/
enum class QUEST_INDEX {
	GATHER_BERRIES = 0,
	FIX_BRIDGE = GATHER_BERRIES + 1,
	QUEST_COUNT = FIX_BRIDGE + 1,
};
/**************/
// QUEST REGISTRY
class QuestRegistry {
private:

	void initGatherBerries() {
		//
		gatherBerries = Quest();
		gatherBerries.childQuests.push_back((int)QUEST_INDEX::FIX_BRIDGE);
		gatherBerries.itemRequirements = {
			{ITEM::APPLE, 3}
		};
		gatherBerries.name = "Gather Berries";
	}

	void initFixBridge() {
		//
		fixBridge = Quest();
		fixBridge.itemRequirements = {
			{ITEM::APPLE, 4}
		};
		fixBridge.name = "Fix Bridge";

	}

	void init() {
		initGatherBerries();
		initFixBridge();
	}
public:
	std::vector<Quest*> quest_list;

	Quest gatherBerries;
	Quest fixBridge;

	QuestRegistry() {
		quest_list.push_back(&gatherBerries);
		quest_list.push_back(&fixBridge);

		init();
	}
};