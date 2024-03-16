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
	Deadly& mob = registry.deadlys.get(entity);
	Motion& motion = registry.motions.get(entity);
	Entity& player = registry.players.entities[0];
	bool stealth = registry.stealth.has(player);
	vec2 playerPos = registry.motions.get(player).position;
	vec2 distVector = motion.position - playerPos;
	float dist = sqrt(distVector.x * distVector.x + distVector.y * distVector.y);
	vec2 dir = glm::normalize(distVector);

	if (mob.state == ENEMY_STATE_ID::IDLE) {
		motion.velocity.x = 0;
		if (mob.aggroDistance > dist && !stealth) { // CHASE
			motion.velocity.x = -dir.x * (motion.speed + 100);
			mob.state = ENEMY_STATE_ID::CHASE;
		}
		else { // RETURN TO POSITION
			vec2 patrolVector = mob.patrolPosition - motion.position;
			float dist2 = sqrt(patrolVector.x * patrolVector.x + patrolVector.y * patrolVector.y);
			vec2 dir2 = glm::normalize(patrolVector);
			motion.velocity.x = dir2.x * motion.speed;
			mob.state = ENEMY_STATE_ID::IDLE;
		}
	}
	else if (mob.state == ENEMY_STATE_ID::ALERT) {
		motion.velocity.x = 0;
		if (mob.aggroDistance > dist && !stealth) {
			motion.velocity.x = -dir.x * (motion.speed + 100);
			mob.state = ENEMY_STATE_ID::CHASE;
		} else if (mob.alertTimer <= 0) {
			mob.state = ENEMY_STATE_ID::IDLE;
			
			// RETURN TO ORIGINAL PATROL;
		}
	}
	else if (mob.state == ENEMY_STATE_ID::CHASE) {
		if (mob.aggroDistance < dist || stealth) {
			mob.state = ENEMY_STATE_ID::ALERT;
			mob.alertTimer = ENEMY_ALERT_TIMER;
		}
	}

	if (motion.velocity.x > 0) {
		motion.scale = vec2(abs(motion.scale.x) * -1.f, abs(motion.scale.y));
	}
	else {
		motion.scale = vec2(abs(motion.scale.x) , abs(motion.scale.y));
	}

	return;
}