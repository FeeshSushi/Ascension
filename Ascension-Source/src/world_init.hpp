#pragma once

#include "common.hpp"
#include "tiny_ecs.hpp"
#include "render_system.hpp"

// These are ahrd coded to the dimensions of the entity texture
const float BUG_BB_WIDTH = 0.6f * 165.f;
const float BUG_BB_HEIGHT = 0.6f * 165.f;
const float EAGLE_BB_WIDTH = 0.6f * 300.f;
const float EAGLE_BB_HEIGHT = 0.6f * 202.f;
const float PLAYER_BB_SIZE = 84.f;
const float ENEMY_BB_SIZE = 84.f;
const float WALL_TILE_SIZE = 64.f;

Entity createGameManager();

// the player
Entity createChicken(RenderSystem* renderer, vec2 pos);
Entity createPlayer(RenderSystem* renderer, vec2 pos);
Entity createDamage(RenderSystem* renderer, vec2 position, vec2 scale, float angle);

// level
Entity createBackground(RenderSystem* renderer, vec2 pos, TEXTURE_ASSET_ID background_asset, vec2 background_scale, float dist);
Entity createCameraTether(RenderSystem* renderer, vec2 pos, vec2 bounds, float zoom);
Entity createSolid(RenderSystem* renderer, vec2 pos, vec2 scale, bool oneWay, int slope);
Entity createGrass(RenderSystem* renderer, vec2 pos);

// interactables
Entity createItem(RenderSystem* renderer, vec2 pos, bool disappears, bool changes);
Entity createSpecificItem(RenderSystem* renderer, vec2 pos, vec2 scale, bool disappears, bool changes, TEXTURE_ASSET_ID id);
Entity createDoor(RenderSystem* renderer, vec2 createPosition, vec2 targetPlayerPosition, vec2 scale, Level targetLevel, LEVEL_INDEX targetLevelIndex, bool needsInteract);
// Entity renderDoor(Entity entity);

Entity createNPC(RenderSystem* renderer, NPCData data);

// the prey
Entity createBug(RenderSystem* renderer, vec2 position);
// the enemy
Entity createEagle(RenderSystem* renderer, vec2 position);
Entity createTree(RenderSystem* renderer, vec2 pos);
Entity createBirdo(RenderSystem* renderer, vec2 pos);
Entity createDiveBirdo(RenderSystem* renderer, vec2 pos);
// a red line for debugging purposes
Entity createLine(vec2 position, vec2 size);
// a egg
Entity createEgg(vec2 pos, vec2 size);
Entity createBush(RenderSystem* renderer, vec2 pos);


