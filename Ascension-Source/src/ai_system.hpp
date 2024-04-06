#pragma once

#include <vector>

#include "tiny_ecs_registry.hpp"
#include "common.hpp"
#include "render_system.hpp"

class AISystem
{
public:
	void step(float elapsed_ms, RenderSystem* renderer);
	void handleTreeAI(Entity& entity);
	void handleBirdAI(Entity& entity, RenderSystem* renderer);
	void handleDiveBirdAI(Entity& entity);
	void handleGuardAI(Entity& entity);
	void handleGuardCaptainAI(Entity& entity);
	void handleGuardSummonAI(Entity& entity);
	void handleBossAI(Entity& entity, RenderSystem* renderer);

	void templateMobAI(Entity& entity, RenderSystem* renderer);

	void doPatrol(Motion& motion, Deadly& deadly, Mob& mob, Physics& physics, Patrol& patrol);
};


/* ENEMY NOTES:
	motion.scale > 0  ==  Facing left
*/

/* BASIC ACTIONS AVAILABLE DURING EACH STATE:
IDLE:
	1.) If player is within aggroDistance, move towards the player and enter CHASE
	2.) If enemy is away from original position, return to original position
	3.) If enemy is a patrol type, move back and forth between original position

ALERT:
	1.) If player is within aggroDistance, move towards the player and enter CHASE
	2.) If alertTimer reaches 0, return to original position and enter IDLE


CHASE:
	1.) If player is within aggroDistance, continue chasing the player
	2.) If player leaves aggroDistance, stay still and enter ALERT

*/

/* UNIQUE ACTIONS FOR ENEMY TYPES (ideas):
TREE:
	Decoys will make tree turn towards decoy, but will not investigate
BIRDO:
	During chase, drop eggs on player
DIVEBIRDO:
	During chase, dive towards player location
GUARD:
	Decoys will make guard investigate location
GUARDCAPT:
	During chase, occasionally will call for guard backup. Must be hit to cancel. Action only occurs once.
*/