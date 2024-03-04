#pragma once
#include "common.hpp"
#include <vector>
#include <unordered_map>
#include "../ext/stb_image/stb_image.h"

// Player component
struct Player
{
	bool key_right, key_left, key_jump;
};

// Eagles have a hard shell
struct Deadly
{

};

// Bug and Chicken have a soft shell
struct Eatable
{

};

struct Camera
{
	vec2 targetPosition = { 0.f, 0.f };
	vec2 position = { 0.f, 0.f };
	float interpSpeed = 0.05;
	float offsetDist = 64.f;
};

// all things that the player can platform with or collide on
struct Solid
{
	vec2 position = { 0, 0 };
};

// invisible things that show up only in debug mode
struct Invisible
{

};

// things the player can interact with upon keypress
struct Interactable {
	bool disappears = true;
	bool changes = false;
};

// All elements with gravity will fall
struct Gravity {
	float grav = 9.8f * 256;
};

// Define animator parameters
struct Animation {
	int numFrames;
	float frameSpeed;
};

struct Background {
	vec2 initPos = { 0.f, 0.f };
	float dist = .9f;
};

// All data relevant to the shape and motion of entities
struct Motion {
	vec2 position = { 0, 0 };
	float angle = 0;
	vec2 velocity = { 0, 0 };
	vec2 curVelocity = { 0, 0 };
	vec2 direction = { 0, 0 };
	vec2 scale = { 10, 10 };
  
	float fastFallMultiplier = 600.f;
	float fallMultiplier = 18.f;
	float lowJumpMultiplier = 10.f;
	float highJumpMultiplier = 7.f;
	float xFloorDrag = 0.9f;
	float xAirDrag = 0.9f; 
	float dashMultiplier = 2.5f;
	float speed = 512.f;
	float maxSpeed = 512.f;

	float dashLeftCounter_ms = 0.f;
	float dashRightCounter_ms = 0.f;
	
	bool applyGroundDrag = false;
	bool applyAirDrag = false;
	bool goingUp = false;
	bool fastFall = false;
	bool dashLeftTest = false;
	bool dashRightTest = false;
	bool inAir = false;
	bool moving = false;
	bool jumpHeld = false;

	float testVar = 0;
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

struct Transition {
	std::string nextLocation = "";
	std::string appearsIn = "";
	vec2 startPos = { 0, 0 };
};

struct drawHelp {
	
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
	BG_FOREST_1_1 = 0,
	BG_FOREST_1_2 = BG_FOREST_1_1 + 1,
	BG_FOREST_1_3 = BG_FOREST_1_2 + 1,

	EAGLE = BG_FOREST_1_3 + 1,
	PLAYER = EAGLE + 1,
	ENEMY = PLAYER + 1,
	SOLID = ENEMY + 1,
	GRASS = SOLID + 1,
	ITEM = GRASS + 1,
	DOOR = ITEM + 1,
	TEXTURE_COUNT = DOOR + 1,
};
const int texture_count = (int)TEXTURE_ASSET_ID::TEXTURE_COUNT;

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
	CHICKEN = 0,
	SPRITE = CHICKEN + 1,
	EGG = SPRITE + 1,
	DEBUG_LINE = EGG + 1,
	SCREEN_TRIANGLE = DEBUG_LINE + 1,
	GEOMETRY_COUNT = SCREEN_TRIANGLE + 1
};
const int geometry_count = (int)GEOMETRY_BUFFER_ID::GEOMETRY_COUNT;

struct RenderRequest {
	TEXTURE_ASSET_ID used_texture = TEXTURE_ASSET_ID::TEXTURE_COUNT;
	EFFECT_ASSET_ID used_effect = EFFECT_ASSET_ID::EFFECT_COUNT;
	GEOMETRY_BUFFER_ID used_geometry = GEOMETRY_BUFFER_ID::GEOMETRY_COUNT;
};

