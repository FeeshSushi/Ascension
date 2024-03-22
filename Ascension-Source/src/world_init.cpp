#include "world_init.hpp"
#include "tiny_ecs_registry.hpp"

DialogueRegistry importDialogue;

Entity createGameManager() {
	auto entity = Entity();

	registry.questmanagers.emplace(entity);
	GameManager& gm = registry.gameManagers.emplace(entity);

	gm.state = GAME_STATE::PLAY;

	return entity;
} 

Entity createBackground(RenderSystem* renderer, 
	vec2 pos, 
	TEXTURE_ASSET_ID background_asset, 
	vec2 background_scale,
	float dist) 
{
	auto entity = Entity();

	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(entity, &mesh);

	auto& motion = registry.motions.emplace(entity);

	// TODO: REMOVE POSITION DEPENDENCE AND USE SOLIDS TO RENDER POSITION
	motion.position = pos;
	motion.angle = 0.0f;
	motion.scale = background_scale;

	auto& background = registry.backgrounds.emplace(entity);

	background.initPos = pos;
	background.dist = dist;

	registry.renderRequests.insert(
		entity,
		{ background_asset, // TEXTURE_COUNT indicates that no txture is needed
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::SPRITE });

	registry.levelElements.emplace(entity);

	return entity;
}

Entity createCameraTether(RenderSystem* renderer, vec2 pos, vec2 bounds, float zoom) {
	auto entity = Entity();

	auto& tether = registry.cameraTethers.emplace(entity);
	tether.position = pos;
	tether.bounds = bounds;
	tether.zoom = zoom;

	registry.levelElements.emplace(entity);
	return entity;
}

Entity createPlayer(RenderSystem* renderer, vec2 pos)
{
	auto entity = Entity();
	auto& mob = registry.mobs.emplace(entity);
	mob.moveSpeed = 512.f;
	mob.jumpSpeed = -950.f;
	mob.hurtSpeed = -200.f;
	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::PLAYER);
	registry.meshPtrs.emplace(entity, &mesh);

	auto& motion = registry.motions.emplace(entity);
	motion.position = pos;
	motion.angle = 0.0f;
	motion.scale = { PLAYER_BB_SIZE, PLAYER_BB_SIZE };

	auto& physics = registry.physicsObjs.emplace(entity);

	Collider& collider = registry.colliders.emplace(entity);
	std::vector<vec2> initialVertices = collider.getConvexHull(mesh);

	for (vec2& cv : initialVertices) {
		cv.x *= 0.4;
		if (cv.y < 0) {
			cv.y *= 0.8;
		}
	}

	collider.hull = initialVertices;

	auto& camera = registry.cameras.emplace(entity);
	camera.position = pos + vec2({ 256.f, -128.f });
	camera.targetPosition = pos;

	registry.players.emplace(entity);
	registry.gravityEntities.emplace(entity);
	registry.renderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::PLAYER,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::SPRITE
		}
	);

	return entity;
}

Entity createNPC(RenderSystem* renderer, NPCData data) {
	auto entity = Entity();

	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(entity, &mesh);

	Motion& npcMotion = registry.motions.emplace(entity);
	npcMotion.position = data.position;
	npcMotion.scale = data.scale;

	auto& interactable = registry.interactables.emplace(entity);
	interactable.disappears = false;
	interactable.changes = false;
	interactable.interactText = "Speak [E]";
	interactable.type = INTERACTABLE_TYPE_ID::NPC;

	Collider& collider = registry.colliders.emplace(entity);
	collider.hull = Collider::getSquareHull(npcMotion);
	

	if (data.speaker != SPEAKER_ID::NO_SPEAKER) {
		Speaker& speaker = registry.speakers.emplace(entity);
		speaker.speaker = data.speaker;
		speaker.complexDialogueSequences = importDialogue.complexSequences[data.speaker];
		speaker.simpleDialogueLines = importDialogue.simpleLines[data.speaker];
	}

	registry.renderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::PLAYER,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::SPRITE
		}
	);

	registry.levelElements.emplace(entity);

	registry.backLevelObjs.emplace(entity);
	return entity;
}

Entity createSolid(RenderSystem* renderer, vec2 position, vec2 scale, bool oneWay, int slope) {
	auto entity = Entity();

	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(entity, &mesh);

	auto& motion = registry.motions.emplace(entity);
	auto& solid = registry.solids.emplace(entity);
	solid.position = position;
	solid.topFaceOnly = oneWay;

	// TODO: REMOVE POSITION DEPENDENCE AND USE SOLIDS TO RENDER POSITION
	motion.position = position;
	motion.angle = 0.0f;
	motion.scale = scale; // vec2({ WALL_TILE_SIZE, WALL_TILE_SIZE });

	if (slope < 0) motion.scale.x = -motion.scale.x;
	
	auto& physics = registry.physicsObjs.emplace(entity);

	Collider& collider = registry.colliders.emplace(entity);
	if (slope != 0) {
		collider.hull = Collider::getSlopedHull(slope);
		registry.renderRequests.insert(
			entity,
			{
				TEXTURE_ASSET_ID::RAMP,
				EFFECT_ASSET_ID::TEXTURED,
				GEOMETRY_BUFFER_ID::SPRITE
			}
		);
	} else {
		collider.hull = Collider::getSquareHull(motion);
		registry.renderRequests.insert(
			entity,
			{
				TEXTURE_ASSET_ID::SOLID,
				EFFECT_ASSET_ID::TEXTURED,
				GEOMETRY_BUFFER_ID::SPRITE
			}
		);
	}


	registry.backLevelObjs.emplace(entity);
	registry.levelElements.emplace(entity);
	return entity;
}

Entity createGrass(RenderSystem* renderer, vec2 position) {
	auto entity = Entity();

	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(entity, &mesh);

	auto& motion = registry.motions.emplace(entity);

	// TODO: REMOVE POSITION DEPENDENCE AND USE SOLIDS TO RENDER POSITION
	motion.position = position;
	motion.angle = 0.0f;
	motion.scale = vec2({ WALL_TILE_SIZE, WALL_TILE_SIZE });

	registry.renderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::GRASS,
			EFFECT_ASSET_ID::WIND_GRASS,
			GEOMETRY_BUFFER_ID::SPRITE
		}
	);

	registry.foregroundDecors.emplace(entity);
	registry.levelElements.emplace(entity);
	return entity;
}

Entity createItem(RenderSystem* renderer, vec2 position, bool disappears, bool changes) {
	auto entity = Entity();

	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(entity, &mesh);

	auto& motion = registry.motions.emplace(entity);
    auto& interactable = registry.interactables.emplace(entity);
	interactable.disappears = disappears;
	interactable.changes = changes;
	interactable.type = INTERACTABLE_TYPE_ID::ITEM;

	motion.position = position;
	motion.angle = 0.0f;
	motion.scale = { WALL_TILE_SIZE, WALL_TILE_SIZE };

	auto& physics = registry.physicsObjs.emplace(entity);
	// COULD ADD GRAVITY

	Collider& collider = registry.colliders.emplace(entity);	
	collider.hull = Collider::getSquareHull(motion);

	/******************TEMPORARY CODE*******************/
	Item& item = registry.items.insert(
		entity,
		{
			ITEM::APPLE
		}
	);
	/******************TEMPORARY CODE*******************/

	registry.renderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::APPLE,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::SPRITE
		}
	);

	registry.foreLevelObjs.emplace(entity);
	registry.levelElements.emplace(entity);
	return entity;
}

Entity createSpecificItem(RenderSystem* renderer, vec2 position, vec2 scale, bool disappears, bool changes, TEXTURE_ASSET_ID id) {
	auto entity = Entity();

	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(entity, &mesh);

	auto& motion = registry.motions.emplace(entity);
	auto& interactable = registry.interactables.emplace(entity);
	interactable.disappears = disappears;
	interactable.changes = changes;
	interactable.type = INTERACTABLE_TYPE_ID::ITEM;

	motion.position = position;
	motion.angle = 0.0f;
	motion.scale = scale;

	auto& physics = registry.physicsObjs.emplace(entity);
	// COULD ADD GRAVITY

	Collider& collider = registry.colliders.emplace(entity);
	collider.hull = Collider::getSquareHull(motion);

	registry.renderRequests.insert(
		entity,
		{
			id,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::SPRITE
		}
	);

	registry.foreLevelObjs.emplace(entity);
	registry.levelElements.emplace(entity);
	return entity;
}
// creates a damage hitbox in front of the player
Entity createDamage(RenderSystem* renderer, vec2 position, vec2 scale, float angle) {
	auto entity = Entity();
	auto& motion = registry.motions.emplace(entity);
	motion.position = position;
	motion.scale = scale;
	motion.angle = angle;

	Collider& collider = registry.colliders.emplace(entity);
	collider.hull = Collider::getSquareHull(motion);
	auto& physics = registry.physicsObjs.emplace(entity);

	//registry.renderRequests.insert(
	//	entity,
	//	{
	//		TEXTURE_ASSET_ID::APPLE,
	//		EFFECT_ASSET_ID::TEXTURED,
	//		GEOMETRY_BUFFER_ID::SPRITE
	//	}
	//);

	registry.foreLevelObjs.emplace(entity);
	registry.dmgTimers.emplace(entity);

	registry.slashAnimations.insert(entity, SlashAnimation(4, 7));

	return entity;
}
 
// refers to any transition that requires an interaction, not just doors
Entity createDoor(RenderSystem* renderer, 
					vec2 createPosition, 
					vec2 targetPlayerPosition,
					vec2 scale,
					Level targetLevel,
					LEVEL_INDEX targetLevelIndex,
					bool needsInteract
				) {
	auto entity = Entity();

	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(entity, &mesh);

	 if (needsInteract) {
	 	auto& interactable = registry.interactables.emplace(entity);
	 	interactable.disappears = false; // TODO: change this to set with parameters only if necessary but for now we're assuming things like doors open/close but dont' disappear
	 	interactable.changes = true;
		interactable.type = INTERACTABLE_TYPE_ID::DOOR;
	 }

	auto& transition = registry.transitions.emplace(entity);
	transition.nextLevel = targetLevel;
	transition.nextPos = targetPlayerPosition;
	transition.needsInteract = needsInteract;
	transition.nextLevelIndex = targetLevelIndex;

	auto& motion = registry.motions.emplace(entity);
	motion.position = createPosition;
	motion.position.y -= WALL_TILE_SIZE / 2;
	motion.angle = 0.0f;
	motion.scale = scale; // TODO? change this to be the actual size of the door

	Collider& collider = registry.colliders.emplace(entity);
	collider.hull = Collider::getSquareHull(motion);

	registry.renderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::DOOR,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::SPRITE
		}
	);
	
	registry.backLevelObjs.emplace(entity);
	registry.levelElements.emplace(entity);
	return entity;
}

// COPY OF OLD DOOR CODE FOR REFERENCE
/*Entity createDoor(RenderSystem* renderer, 
					vec2 position, 
					std::string filepath, 
					std::string currentLevel) {
	auto entity = Entity();

	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(entity, &mesh);

	auto& motion = registry.motions.emplace(entity);
	auto& interactable = registry.interactables.emplace(entity);
	auto& transition = registry.transitions.emplace(entity);
	interactable.disappears = false; // TODO: change this to set with parameters only if necessary but for now we're assuming things like doors open/close but dont' disappear
	interactable.changes = true;
	transition.nextLocation = filepath;
	transition.appearsIn = currentLevel;
	// transition.startpos = some starting position we get from the parameters
	motion.position = position;
	motion.angle = 0.0f;
	motion.scale = { WALL_TILE_SIZE, WALL_TILE_SIZE * 2 }; // TODO? change this to be the actual size of the door

	registry.renderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::DOOR,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::SPRITE
		}
	);
	registry.levelElements.emplace(entity);
	return entity;
}*/

/*Entity renderDoor(Entity entity) {
	registry.renderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::DOOR,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::SPRITE
		}
	);
	return entity;
}*/

/*
Entity createBug(RenderSystem* renderer, vec2 position)
{
	// Reserve en entity
	auto entity = Entity();

	// Store a reference to the potentially re-used mesh object
	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(entity, &mesh);

	// Initialize the position, scale, and physics components
	auto& motion = registry.motions.emplace(entity);
	motion.angle = 0.f;
	motion.velocity = { 0, 50 };
	motion.position = position;

	// Setting initial values, scale is negative to make it face the opposite way
	motion.scale = vec2({ -BUG_BB_WIDTH, BUG_BB_HEIGHT });

	// Create an (empty) Bug component to be able to refer to all bug
	registry.eatables.emplace(entity);
	registry.renderRequests.insert(
		entity,
		{ TEXTURE_ASSET_ID::BUG,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::SPRITE });

	return entity;
}
*/

// TODO: CHANGE TO FLYING MOB
Entity createEagle(RenderSystem* renderer, vec2 position)
{
	auto entity = Entity();

	// Store a reference to the potentially re-used mesh object (the value is stored in the resource cache)
	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(entity, &mesh);

	// Initialize the motion
	auto& motion = registry.motions.emplace(entity);
	auto& grav = registry.gravityEntities.emplace(entity);
	motion.angle = 0.f;
	motion.position = position;

	// Setting initial values, scale is negative to make it face the opposite way
	motion.scale = vec2({ -EAGLE_BB_WIDTH, EAGLE_BB_HEIGHT });

	// Create and (empty) Eagle component to be able to refer to all eagles
	registry.deadlys.emplace(entity);
	registry.renderRequests.insert(
		entity,
		{ TEXTURE_ASSET_ID::EAGLE,
		 EFFECT_ASSET_ID::TEXTURED,
		 GEOMETRY_BUFFER_ID::SPRITE });

	registry.levelElements.emplace(entity);
	return entity;
}
Entity createBirdo(RenderSystem* renderer, vec2 pos)
{
	auto entity = Entity();
	auto& mob = registry.mobs.emplace(entity);
	mob.moveSpeed = 400.f;
	mob.jumpSpeed = 0.f;

	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(entity, &mesh);

	auto& motion = registry.motions.emplace(entity);

	auto& deadly = registry.deadlys.emplace(entity);
	deadly.type = ENEMY_TYPE_ID::BIRDO;
	deadly.state = ENEMY_STATE_ID::IDLE;
	deadly.aggroDistance = 500;
	deadly.patrolPosition = pos;

	motion.angle = 0.f;
	motion.position = pos;
	motion.scale = { ENEMY_BB_SIZE, ENEMY_BB_SIZE };

	auto& physics = registry.physicsObjs.emplace(entity);

	Collider& collider = registry.colliders.emplace(entity);
	collider.hull = Collider::getSquareHull(motion);

	registry.renderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::ENEMY,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::SPRITE
		}
	);

	registry.levelElements.emplace(entity);
	return entity;
}

Entity createDiveBirdo(RenderSystem* renderer, vec2 pos)
{
	auto entity = Entity();
	auto& mob = registry.mobs.emplace(entity);
	mob.moveSpeed = 400.f;
	mob.jumpSpeed = 0.f;

	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(entity, &mesh);

	auto& motion = registry.motions.emplace(entity);

	auto& deadly = registry.deadlys.emplace(entity);
	deadly.type = ENEMY_TYPE_ID::DIVE_BIRDO;
	deadly.state = ENEMY_STATE_ID::IDLE;
	deadly.aggroDistance = 500;
	deadly.patrolPosition = pos;

	motion.angle = 0.f;
	motion.position = pos;
	motion.scale = { ENEMY_BB_SIZE, ENEMY_BB_SIZE };

	auto& physics = registry.physicsObjs.emplace(entity);

	Collider& collider = registry.colliders.emplace(entity);
	collider.hull = Collider::getSquareHull(motion);

	registry.renderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::ENEMY,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::SPRITE
		}
	);

	registry.levelElements.emplace(entity);
	return entity;
}

Entity createTree(RenderSystem* renderer, vec2 pos)
{
	auto entity = Entity();
	auto& mob = registry.mobs.emplace(entity);
	mob.moveSpeed = 150.f;
	mob.jumpSpeed = -1000.f;

	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(entity, &mesh);

	auto& motion = registry.motions.emplace(entity);
	registry.gravityEntities.emplace(entity);

	auto& deadly = registry.deadlys.emplace(entity);
	deadly.type = ENEMY_TYPE_ID::TREE;
	deadly.state = ENEMY_STATE_ID::IDLE;
	deadly.aggroDistance = 300;
	deadly.patrolPosition = pos;

	motion.angle = 0.f;
	motion.position = pos;
	motion.scale = { ENEMY_BB_SIZE, ENEMY_BB_SIZE };

	auto& physics = registry.physicsObjs.emplace(entity);

	Collider& collider = registry.colliders.emplace(entity);
	collider.hull = Collider::getSquareHull(motion);

	registry.renderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::ENEMY,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::SPRITE
		}
	);

	registry.levelElements.emplace(entity);
	return entity;
}

Entity createLine(vec2 position, vec2 scale)
{
	Entity entity = Entity();

	// Store a reference to the potentially re-used mesh object (the value is stored in the resource cache)
	registry.renderRequests.insert(
		entity,
		{ TEXTURE_ASSET_ID::TEXTURE_COUNT,
		 EFFECT_ASSET_ID::EGG,
		 GEOMETRY_BUFFER_ID::DEBUG_LINE });

	// Create motion
	Motion& motion = registry.motions.emplace(entity);
	motion.angle = 0.f;
	motion.position = position;
	motion.scale = scale;

	registry.debugComponents.emplace(entity);
	return entity;
}

Entity createEgg(vec2 pos, vec2 size)
{
	auto entity = Entity();

	// Setting initial motion values
	Motion& motion = registry.motions.emplace(entity);
	motion.position = pos;
	motion.angle = 0.f;
	motion.scale = size;
	registry.gravityEntities.emplace(entity);
	Physics& physics = registry.physicsObjs.emplace(entity);
	physics.velocity.y = 100.f;

	// Create and (empty) Chicken component to be able to refer to all eagles
	registry.projectiles.emplace(entity);
	Collider& collider = registry.colliders.emplace(entity);
	collider.hull = Collider::getSquareHull(motion);
	registry.renderRequests.insert(
		entity,
		{ TEXTURE_ASSET_ID::APPLE,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::SPRITE
		});

	registry.foreLevelObjs.emplace(entity);
	registry.levelElements.emplace(entity);
	return entity;
}

Entity createBush(RenderSystem* renderer, vec2 position)
{
auto entity = Entity();

	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(entity, &mesh);

	auto& motion = registry.motions.emplace(entity);
    auto& interactable = registry.interactables.emplace(entity);
	motion.position = position;
	motion.angle = 0.0f;
	motion.scale = { WALL_TILE_SIZE, WALL_TILE_SIZE };
	interactable.type = INTERACTABLE_TYPE_ID::STEALTH;

	Collider& collider = registry.colliders.emplace(entity);	
	collider.hull = Collider::getSquareHull(motion);

	registry.renderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::BLUEBERRY,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::SPRITE
		}
	);

	registry.backLevelObjs.emplace(entity);
	registry.levelElements.emplace(entity);
	return entity;
}