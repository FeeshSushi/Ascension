// internal
#include "ai_system.hpp"
#include <iostream>
#include "render_system.hpp"

void AISystem::step(float elapsed_ms, RenderSystem& renderer)
{
	for (Entity e : registry.deadlys.entities) {
		Deadly& ai = registry.deadlys.get(e);
		if (ai.type == ENEMY_TYPE_ID::TREE) {
			handleTreeAI(e, renderer);
		}
	}

}



void AISystem::handleTreeAI(Entity& entity, RenderSystem& renderer) {
	Deadly& deadly = registry.deadlys.get(entity);
	Mob& mob = registry.mobs.get(entity);
	Motion& motion = registry.motions.get(entity);
	Physics& physics = registry.physicsObjs.get(entity);
	Entity& player = registry.players.entities[0];
	bool stealth = registry.stealth.has(player);
	vec2 playerPos = registry.motions.get(player).position;
	vec2 distVector = motion.position - playerPos;
	float dist = sqrt(distVector.x * distVector.x + distVector.y * distVector.y);
	vec2 dir = glm::normalize(distVector);

	
	if (deadly.state == ENEMY_STATE_ID::IDLE) {
		physics.targetVelocity.x = 0;
		if (deadly.aggroDistance > dist && !stealth) { // CHASE
			physics.targetVelocity.x = -dir.x * (mob.moveSpeed + 100);
			deadly.state = ENEMY_STATE_ID::CHASE;
		}
		
		else { // RETURN TO POSITION
			vec2 patrolVector = deadly.patrolPosition - motion.position;
			vec2 dir2 = glm::normalize(patrolVector);
			int xdir = (patrolVector.x > 0.f) - (patrolVector.x < 0.f);
			physics.targetVelocity.x = xdir * mob.moveSpeed;
			deadly.state = ENEMY_STATE_ID::IDLE;
		}
	}
	else if (deadly.state == ENEMY_STATE_ID::ALERT) {
		physics.targetVelocity.x = 0;
		if (deadly.aggroDistance > dist && !stealth) {
			physics.targetVelocity.x = -dir.x * (mob.moveSpeed + 100);
			deadly.state = ENEMY_STATE_ID::CHASE;
		} else if (deadly.alertTimer <= 0) {
			deadly.state = ENEMY_STATE_ID::IDLE;
			
			// RETURN TO ORIGINAL PATROL;
		}
	}
	else if (deadly.state == ENEMY_STATE_ID::CHASE) {
		if (deadly.aggroDistance < dist || stealth) {
			deadly.state = ENEMY_STATE_ID::ALERT;
			deadly.alertTimer = ENEMY_ALERT_TIMER;
		}
	}

	if (physics.velocity.x > 0) {
		motion.scale = vec2(abs(motion.scale.x) * -1.f, abs(motion.scale.y));
	}
	else {
		motion.scale = vec2(abs(motion.scale.x) , abs(motion.scale.y));
	}
	
	return;
}