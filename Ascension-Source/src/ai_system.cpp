// internal
#include "ai_system.hpp"
#include <iostream>
#include "render_system.hpp"

void AISystem::step(float elapsed_ms, RenderSystem& renderer)
{
	auto& runAnimationContainer = registry.runAnimations;
	auto& jumpUpAnimationContainer = registry.jumpUpAnimations;
	auto& renderRequestsContainer = registry.renderRequests;
	auto& deathAnimationContainer = registry.deathAnimations;

	for (Entity entity : deathAnimationContainer.entities) {
		DeathAnimation& deathAnimation = deathAnimationContainer.get(entity);

		if (deathAnimation.currTime >= deathAnimation.frameSpeed) {
			renderRequestsContainer.remove(entity);
			renderRequestsContainer.insert(entity, {
				allEntityRunFrameVectors[deathAnimation.runFrameVectorIndex][deathAnimation.currentFrame],
							EFFECT_ASSET_ID::TEXTURED,
							GEOMETRY_BUFFER_ID::SPRITE
				});

			//end of death animation cycle, we do not want it to loop
			if (deathAnimation.currentFrame + 1 >= deathAnimation.numFrames) {
				deathAnimation.currentFrame = 0;
				deathAnimationContainer.remove(entity);
			}
			else {
				deathAnimation.currentFrame++;
			}
			deathAnimation.currTime = 0;
		}
		else {
			deathAnimation.currTime += elapsed_ms;
		}
	}

	for (Entity entity : jumpUpAnimationContainer.entities) {
		JumpUpAnimation& jumpUpAnimation = jumpUpAnimationContainer.get(entity);
		if (jumpUpAnimation.currTime >= jumpUpAnimation.frameSpeed) {
			/*std::cout << "current frame: " << runAnimation.currentFrame << std::endl;*/
			renderRequestsContainer.remove(entity);
			renderRequestsContainer.insert(entity, {
				allEntityRunFrameVectors[jumpUpAnimation.runFrameVectorIndex][jumpUpAnimation.currentFrame],
							EFFECT_ASSET_ID::TEXTURED,
							GEOMETRY_BUFFER_ID::SPRITE
				});


			if (jumpUpAnimation.currentFrame + 1 >= jumpUpAnimation.numFrames) {
				jumpUpAnimation.currentFrame = 0;
			}
			else {
				jumpUpAnimation.currentFrame++;
			}
			jumpUpAnimation.currTime = 0;
		}
		else {
			jumpUpAnimation.currTime += elapsed_ms;
		}
	}

	for (Entity entity : runAnimationContainer.entities) {
		RunAnimation& runAnimation = runAnimationContainer.get(entity);
		if (runAnimation.currTime >= runAnimation.frameSpeed) {
			/*std::cout << "current frame: " << runAnimation.currentFrame << std::endl;*/
			renderRequestsContainer.remove(entity);
			renderRequestsContainer.insert(entity, {
				allEntityRunFrameVectors[runAnimation.runFrameVectorIndex][runAnimation.currentFrame],
	/*			playerRunFrames[runAnimation.currentFrame],*/
				EFFECT_ASSET_ID::TEXTURED,
				GEOMETRY_BUFFER_ID::SPRITE
				});


			if (runAnimation.currentFrame + 1 >= runAnimation.numFrames) {
				runAnimation.currentFrame = 0;
			}
			else {
				runAnimation.currentFrame++;
			}
			runAnimation.currTime = 0;
		}
		else {
			runAnimation.currTime += elapsed_ms;
		}
	}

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