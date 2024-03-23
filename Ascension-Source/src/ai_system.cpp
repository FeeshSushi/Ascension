// internal
#include "ai_system.hpp"
#include <iostream>
#include <world_init.hpp>


void AISystem::step(float elapsed_ms, RenderSystem* renderer)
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
			handleTreeAI(e);
		} else if (ai.type == ENEMY_TYPE_ID::BIRDO) {
			handleBirdAI(e, renderer);
		} else if (ai.type == ENEMY_TYPE_ID::DIVE_BIRDO) {
			handleDiveBirdAI(e);
		} else if (ai.type == ENEMY_TYPE_ID::GUARD) {
			handleGuardAI(e);
		}
	}

}



void AISystem::handleTreeAI(Entity& entity) {
	Player& playerCom = registry.players.components[0];
	Deadly& deadly = registry.deadlys.get(entity);
	Mob& mob = registry.mobs.get(entity);
	Motion& motion = registry.motions.get(entity);
	Physics& physics = registry.physicsObjs.get(entity);
	Entity& player = registry.players.entities[0];
	GameManager& gm = registry.gameManagers.components[0];
	bool stealth = registry.stealth.has(player);


	vec2 playerPos = registry.motions.get(player).position;
	vec2 distVector = motion.position - playerPos;
	float dist = sqrt(distVector.x * distVector.x + distVector.y * distVector.y);
	vec2 dir = glm::normalize(distVector);

	
	if (deadly.state == ENEMY_STATE_ID::IDLE) {
		physics.targetVelocity.x = 0;
		physics.targetVelocity.y = 0;
		if (deadly.aggroDistance/1.3 > dist && !gm.stealth) { // CHASE
			physics.targetVelocity.x = -dir.x * (mob.moveSpeed + 100);
			deadly.state = ENEMY_STATE_ID::CHASE;
			if (gm.enemiesInBattle.size() == 0 && gm.musicTimer <= 0) {
				gm.musicTimer = 2000;
			}
			gm.enemiesInBattle.insert(entity);
		}
		else { // RETURN TO POSITION
			if (abs(motion.position.x - deadly.patrolPosition.x) > 30 || abs(motion.position.y - deadly.patrolPosition.y) > 30) {
				vec2 patrolVector = deadly.patrolPosition - motion.position;
				vec2 dir2 = glm::normalize(patrolVector);
				int xdir = (patrolVector.x > 0.f) - (patrolVector.x < 0.f);
				physics.targetVelocity.x = xdir * mob.moveSpeed;
				deadly.state = ENEMY_STATE_ID::IDLE;
			}
			else {
				physics.velocity.x = 0;
				physics.velocity.y = 0;
			}
		}
	}
	else if (deadly.state == ENEMY_STATE_ID::ALERT) {
		physics.targetVelocity.x = 0;
		physics.targetVelocity.y = 0;
		if (deadly.aggroDistance > dist && !stealth) {
			physics.targetVelocity.x = -dir.x * (mob.moveSpeed + 100);
			deadly.state = ENEMY_STATE_ID::CHASE;
		}
		else if (deadly.alertTimer <= 0) {
			deadly.state = ENEMY_STATE_ID::IDLE;
			if (gm.enemiesInBattle.size() == 1 && gm.musicTimer <= 0) {
				gm.musicTimer = 2000;
			}
			gm.enemiesInBattle.erase(entity);
		}
	}
	else if (deadly.state == ENEMY_STATE_ID::CHASE) {
		if (deadly.aggroDistance < dist || gm.stealth) {
			deadly.state = ENEMY_STATE_ID::ALERT;
			deadly.alertTimer = ENEMY_ALERT_TIMER;
		}
	}

	if (physics.velocity.x > 0) {
		motion.scale = vec2(abs(motion.scale.x) * -1.f, abs(motion.scale.y));
	}
	else {
		motion.scale = vec2(abs(motion.scale.x), abs(motion.scale.y));
	}
	
	return;
}


void AISystem::handleDiveBirdAI(Entity& entity) {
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
	std::cout << "attack? " << deadly.attacking << std::endl;
	std::cout << "attack timer: " << deadly.attackTimer << std::endl;

	// beginning
	// deadly.attacking = false;
	// deadly.attackTimer = 0;

	/*if (deadly.aggroDistance > dist && !stealth && deadly.attackTimer <= 0) {
		deadly.attacking = false;
		deadly.attackTimer = 5000;
		deadly.originalPosition = motion.position;
	}

	if (deadly.attackTimer <= 0) {
		deadly.originalPosition = motion.position;
		vec2 distVector = motion.position - playerPos;
		float dist = sqrt(distVector.x * distVector.x + distVector.y * distVector.y);
		vec2 dir = glm::normalize(distVector);
		physics.targetVelocity.x = dir.x * (mob.moveSpeed + 100);
		physics.targetVelocity.y = -dir.y * (mob.moveSpeed + 300);
		deadly.attackTimer = 5000;
	}
	if (physics.velocity.y == 0) {
		vec2 distVector = deadly.originalPosition - playerPos;
		float dist = sqrt(distVector.x * distVector.x + distVector.y * distVector.y);
		vec2 dir = glm::normalize(distVector);
		physics.targetVelocity.x = -dir.x * (mob.moveSpeed + 100);
		physics.targetVelocity.y = dir.y * (mob.moveSpeed + 300);
	}*/
	/*
	// detected player
	if (deadly.aggroDistance > dist && !stealth && deadly.attackTimer <= 0 && deadly.state != ENEMY_STATE_ID::CHASE) {
		deadly.attacking = false;
		deadly.attackTimer = 5000;
		deadly.state = ENEMY_STATE_ID::CHASE;
	}

	// timer over
	if (deadly.attackTimer <= 0 && motion.position.y <= playerPos.y && !deadly.attacking) {
		deadly.attacking = true;
		deadly.targetPosition = playerPos;
		deadly.originalPosition = motion.position;
		physics.velocity.y = 500;	
	}

	// reaches the bottom of the dive
	// deadly.attacking = true;
	// deadly.attackTimer = 0;
	std::cout << "velocity" << physics.velocity.y << std::endl;
	if (physics.velocity.y == 0 && deadly.attacking && deadly.attackTimer <= 0) {
		physics.velocity.y = -500;
	}

	// rises back to original Y position
	if (motion.position.y == deadly.originalPosition.y && deadly.attacking && deadly.attackTimer <= 0) {
		deadly.attacking = false;
		deadly.attackTimer = 5000;
	}*/

	
	//if (deadly.state == ENEMY_STATE_ID::IDLE) {
	//	std::cout << "Idling" << std::endl;
	//	physics.targetVelocity.x = 0;
	//	if (deadly.aggroDistance > dist && !stealth) { // CHASE
	//		physics.targetVelocity.x = -dir.x * (mob.moveSpeed + 100);
	//		deadly.state = ENEMY_STATE_ID::CHASE;
	//		deadly.attacking = true;
	//	}
	//	else { // RETURN TO POSITION
	//		vec2 patrolVector = deadly.patrolPosition - motion.position;
	//		vec2 dir2 = glm::normalize(patrolVector);
	//		int xdir = (patrolVector.x > 0.f) - (patrolVector.x < 0.f);
	//		physics.targetVelocity.x = xdir * mob.moveSpeed;
	//		deadly.state = ENEMY_STATE_ID::IDLE;
	//	}
	//}
	//else if (deadly.state == ENEMY_STATE_ID::ALERT) {
	//	physics.targetVelocity.x = 0;
	//	physics.targetVelocity.y = 0;
	//	if (deadly.aggroDistance > dist && !stealth) {
	//		physics.targetVelocity.x = -dir.x * (mob.moveSpeed + 100);
	//		deadly.state = ENEMY_STATE_ID::CHASE;
	//		deadly.attacking = true;
	//	} else if (deadly.alertTimer <= 0) {
	//		deadly.state = ENEMY_STATE_ID::IDLE;
	//		
	//		// RETURN TO ORIGINAL PATROL;
	//	}
	//		
	//	
	//}
	//else if (deadly.state == ENEMY_STATE_ID::CHASE) {
	//	if (deadly.attacking) { // DIVING
	//		if (abs(motion.position.y - deadly.targetPosition.y) < 50) {
	//			physics.targetVelocity.y = -500;
	//			deadly.attacking = false;
	//			deadly.attackTimer = 5000;
	//		} else {
	//			vec2 distVector2 = motion.position - deadly.targetPosition;
	//			float dist2 = sqrt(distVector.x * distVector.x + distVector.y * distVector.y);
	//			vec2 dir2 = glm::normalize(distVector);
	//			physics.targetVelocity.x = -dir2.x * (mob.moveSpeed + 100);
	//			physics.targetVelocity.y = -dir2.y * (mob.moveSpeed + 300);
	//		}
	//	} else { //  PATROLLING
	//		if (deadly.aggroDistance < dist || stealth) {
	//		deadly.state = ENEMY_STATE_ID::ALERT;
	//		deadly.alertTimer = ENEMY_ALERT_TIMER;
	//		}

	//		if (motion.position.y + 300 > playerPos.y) {
	//		physics.targetVelocity.y = -250;
	//		} else if (motion.position.y - 300 < playerPos.y){
	//			physics.targetVelocity.y = 250;
	//		} else {
	//			physics.targetVelocity.y = 0;
	//		}

	//		if (deadly.chaseTimer <= 0) {
	//			physics.targetVelocity.x = -dir.x * (mob.moveSpeed + 100);
	//			deadly.chaseTimer = 2000;
	//		}

	//		if (deadly.attackTimer <= 0) {
	//			physics.targetVelocity.x = -dir.x * (mob.moveSpeed + 100);
	//			physics.targetVelocity.y = -dir.y * (mob.moveSpeed + 300);
	//			deadly.targetPosition = playerPos;
	//			deadly.attacking = true;
	//		}	
	//	}
	//		
	//}

	if (physics.velocity.x > 0) {
		motion.scale = vec2(abs(motion.scale.x) * -1.f, abs(motion.scale.y));
	}
	else {
		motion.scale = vec2(abs(motion.scale.x), abs(motion.scale.y));
	}
}

void AISystem::handleBirdAI(Entity& entity, RenderSystem* renderer) {
	Deadly& deadly = registry.deadlys.get(entity);
	Mob& mob = registry.mobs.get(entity);
	Motion& motion = registry.motions.get(entity);
	Physics& physics = registry.physicsObjs.get(entity);
	Entity& player = registry.players.entities[0];
	Player& playerCom = registry.players.get(player);
	GameManager& gm = registry.gameManagers.components[0];
	bool stealth = registry.stealth.has(player);


	vec2 playerPos = registry.motions.get(player).position;
	vec2 distVector = motion.position - playerPos;
	float dist = sqrt(distVector.x * distVector.x + distVector.y * distVector.y);
	vec2 dir = glm::normalize(distVector);

	
	if (deadly.state == ENEMY_STATE_ID::IDLE) {
		physics.targetVelocity.x = 0;
		physics.targetVelocity.y = 0;
		if (deadly.aggroDistance/1.3 > dist && !gm.stealth) { // CHASE
			physics.targetVelocity.x = -dir.x * (mob.moveSpeed + 100);
			deadly.state = ENEMY_STATE_ID::CHASE;
			if (gm.enemiesInBattle.size() == 0 && gm.musicTimer <= 0) {
				gm.musicTimer = 2000;
			}
			gm.enemiesInBattle.insert(entity);
		}
		else { // RETURN TO POSITION
			if (abs(motion.position.x - deadly.patrolPosition.x) > 30 || abs(motion.position.y - deadly.patrolPosition.y) > 30) {
				vec2 patrolVector = deadly.patrolPosition - motion.position;
				vec2 dir2 = glm::normalize(patrolVector);
				int xdir = (patrolVector.x > 0.f) - (patrolVector.x < 0.f);
				physics.targetVelocity.x = xdir * mob.moveSpeed;
				int ydir = (patrolVector.y > 0.f) - (patrolVector.y < 0.f);
				physics.targetVelocity.y = ydir * mob.moveSpeed;
				deadly.state = ENEMY_STATE_ID::IDLE;
			}
			else {
				physics.velocity.x = 0;
				physics.velocity.y = 0;
			}
		}
	}
	else if (deadly.state == ENEMY_STATE_ID::ALERT) {

		physics.targetVelocity.x = 0;
		physics.targetVelocity.y = 0;
		if (deadly.aggroDistance > dist && !stealth) {
			physics.targetVelocity.x = -dir.x * (mob.moveSpeed + 100);
			deadly.state = ENEMY_STATE_ID::CHASE;
			gm.enemiesInBattle.insert(entity);
		}
		else if (deadly.alertTimer <= 0) {
			deadly.state = ENEMY_STATE_ID::IDLE;
			if (gm.enemiesInBattle.size() == 1 && gm.musicTimer <= 0) {
				gm.musicTimer = 2000;
			}
			gm.enemiesInBattle.erase(entity);
		}
	}
	else if (deadly.state == ENEMY_STATE_ID::CHASE) {
		if (deadly.aggroDistance < dist || gm.stealth) {
			deadly.state = ENEMY_STATE_ID::ALERT;
			deadly.alertTimer = ENEMY_ALERT_TIMER;
		}

		if (motion.position.y + 300 > playerPos.y) {
			physics.targetVelocity.y = -250;
		} else if (motion.position.y - 300 < playerPos.y){
			physics.targetVelocity.y = 250;
		} else {
			physics.targetVelocity.y = 0;
		}
		if (deadly.chaseTimer <= 0) {
			physics.targetVelocity.x = -dir.x * (mob.moveSpeed + 100);
			deadly.chaseTimer = 2000;
		}
		if (deadly.attackTimer <= 0 && abs(motion.position.x - playerPos.x) < 30) {
			createProjectile(renderer, motion.position, 0.f, PROJECTILE_TYPE_ID::ENEMY_EGG);
			deadly.attackTimer = 4000; 
		}		
	}

	if (physics.velocity.x > 0) {
		motion.scale = vec2(abs(motion.scale.x) * -1.f, abs(motion.scale.y));
	}
	else {
		motion.scale = vec2(abs(motion.scale.x), abs(motion.scale.y));
	}
	
	return;
}

void AISystem::handleGuardAI(Entity& entity) {
	Player& playerCom = registry.players.components[0];
	Deadly& deadly = registry.deadlys.get(entity);
	Mob& mob = registry.mobs.get(entity);
	Motion& motion = registry.motions.get(entity);
	Physics& physics = registry.physicsObjs.get(entity);
	Entity& player = registry.players.entities[0];
	GameManager& gm = registry.gameManagers.components[0];
	bool stealth = registry.stealth.has(player);


	vec2 playerPos = registry.motions.get(player).position;
	vec2 distVector = motion.position - playerPos;
	float dist = sqrt(distVector.x * distVector.x + distVector.y * distVector.y);
	vec2 dir = glm::normalize(distVector);

	vec2 decoyDistVector = motion.position - gm.decoyPosition;
	float decoyDist = sqrt(decoyDistVector.x * decoyDistVector.x + decoyDistVector.y * decoyDistVector.y);
	vec2 decoyDir = glm::normalize(decoyDistVector);


	if (deadly.state == ENEMY_STATE_ID::IDLE) {
		physics.targetVelocity.x = 0;
		physics.targetVelocity.y = 0;
		if (deadly.aggroDistance / 1.3 > dist && !gm.stealth) { // CHASE
			physics.targetVelocity.x = -dir.x * (mob.moveSpeed + 100);
			deadly.state = ENEMY_STATE_ID::CHASE;
			if (gm.enemiesInBattle.size() == 0 && gm.musicTimer <= 0) {
				gm.musicTimer = 2000;
			}
			gm.enemiesInBattle.insert(entity);
		}
		else if (deadly.alertDistance > decoyDist && gm.decoyTimer > 0) {
			physics.targetVelocity.x = -decoyDir.x * (mob.moveSpeed + 200);
			deadly.state = ENEMY_STATE_ID::ALERT;
			deadly.alertTimer = ENEMY_ALERT_TIMER;
		}
		else { // RETURN TO POSITION
			if (abs(motion.position.x - deadly.patrolPosition.x) > 30) {
				vec2 patrolVector = deadly.patrolPosition - motion.position;
				vec2 dir2 = glm::normalize(patrolVector);
				int xdir = (patrolVector.x > 0.f) - (patrolVector.x < 0.f);
				physics.targetVelocity.x = xdir * mob.moveSpeed;
				deadly.state = ENEMY_STATE_ID::IDLE;
			}
			else {
				physics.velocity.x = 0;
				physics.velocity.y = 0;
			}
		}
	}
	else if (deadly.state == ENEMY_STATE_ID::ALERT) {
		physics.targetVelocity.x = 0;
		physics.targetVelocity.y = 0;
		if (deadly.aggroDistance > dist && !stealth) {
			physics.targetVelocity.x = -dir.x * (mob.moveSpeed + 100);
			deadly.state = ENEMY_STATE_ID::CHASE;
			if (gm.enemiesInBattle.size() == 0 && gm.musicTimer <= 0) {
				gm.musicTimer = 2000;
			}
			gm.enemiesInBattle.insert(entity);
		}
		else if (gm.decoyTimer > 0) {
			if (abs(motion.position.x - gm.decoyPosition.x) > 50) {
				physics.targetVelocity.x = -decoyDir.x * (mob.moveSpeed + 200);
			}
		}
		else if (deadly.alertTimer <= 0) {
			deadly.state = ENEMY_STATE_ID::IDLE;
			if (gm.enemiesInBattle.size() == 1 && gm.musicTimer <= 0) {
				gm.musicTimer = 2000;
			}
			gm.enemiesInBattle.erase(entity);
		}
		else std::cout << deadly.alertTimer << std::endl;
	}
	else if (deadly.state == ENEMY_STATE_ID::CHASE) {
		if (deadly.aggroDistance*1.3 < dist || gm.stealth) {
			deadly.state = ENEMY_STATE_ID::ALERT;
			deadly.alertTimer = ENEMY_ALERT_TIMER;
		}
		if (deadly.chaseTimer <= 0) {
			physics.targetVelocity.x = -dir.x * (mob.moveSpeed + 100);
			deadly.chaseTimer = 500;
		}
	}

	if (physics.velocity.x > 0) {
		motion.scale = vec2(abs(motion.scale.x) * -1.f, abs(motion.scale.y));
	}
	else {
		motion.scale = vec2(abs(motion.scale.x), abs(motion.scale.y));
	}

	return;
}

void AISystem::templateMobAI(Entity& entity) {
	Player& playerCom = registry.players.components[0];
	Deadly& deadly = registry.deadlys.get(entity);
	Mob& mob = registry.mobs.get(entity);
	Motion& motion = registry.motions.get(entity);
	Physics& physics = registry.physicsObjs.get(entity);
	Entity& player = registry.players.entities[0];
	GameManager& gm = registry.gameManagers.components[0];
	bool stealth = registry.stealth.has(player);


	vec2 playerPos = registry.motions.get(player).position;
	vec2 distVector = motion.position - playerPos;
	float dist = sqrt(distVector.x * distVector.x + distVector.y * distVector.y);
	vec2 dir = glm::normalize(distVector);

	vec2 decoyDistVector = motion.position - gm.decoyPosition;
	float decoyDist = sqrt(decoyDistVector.x * decoyDistVector.x + decoyDistVector.y * decoyDistVector.y);
	vec2 decoyDir = glm::normalize(decoyDistVector);


	if (deadly.state == ENEMY_STATE_ID::IDLE) {
		physics.targetVelocity.x = 0;
		physics.targetVelocity.y = 0;
		if (deadly.aggroDistance / 1.3 > dist && !gm.stealth) { // CHASE
			physics.targetVelocity.x = -dir.x * (mob.moveSpeed + 100);
			deadly.state = ENEMY_STATE_ID::CHASE;
			if (gm.enemiesInBattle.size() == 0 && gm.musicTimer <= 0) {
				gm.musicTimer = 2000;
			}
			gm.enemiesInBattle.insert(entity);
		}
		else if (deadly.alertDistance > decoyDist && gm.decoyTimer > 0) {
			physics.targetVelocity.x = -decoyDir.x * (mob.moveSpeed + 200);
			deadly.state = ENEMY_STATE_ID::ALERT;
			deadly.alertTimer = ENEMY_ALERT_TIMER;
		}
		else { // RETURN TO POSITION
			if (abs(motion.position.x - deadly.patrolPosition.x) > 30) {
				vec2 patrolVector = deadly.patrolPosition - motion.position;
				vec2 dir2 = glm::normalize(patrolVector);
				int xdir = (patrolVector.x > 0.f) - (patrolVector.x < 0.f);
				physics.targetVelocity.x = xdir * mob.moveSpeed;
				deadly.state = ENEMY_STATE_ID::IDLE;
			}
			else {
				physics.velocity.x = 0;
				physics.velocity.y = 0;
			}
		}
	}
	else if (deadly.state == ENEMY_STATE_ID::ALERT) {
		physics.targetVelocity.x = 0;
		physics.targetVelocity.y = 0;
		if (deadly.aggroDistance > dist && !stealth) {
			physics.targetVelocity.x = -dir.x * (mob.moveSpeed + 100);
			deadly.state = ENEMY_STATE_ID::CHASE;
		}
		else if (gm.decoyTimer > 0) {
			if (abs(motion.position.x - gm.decoyPosition.x) > 50) {
				physics.targetVelocity.x = -decoyDir.x * (mob.moveSpeed + 200);
			}
		}
		else if (deadly.alertTimer <= 0) {
			deadly.state = ENEMY_STATE_ID::IDLE;
			if (gm.enemiesInBattle.size() == 1 && gm.musicTimer <= 0) {
				gm.musicTimer = 2000;
			}
			gm.enemiesInBattle.erase(entity);
		}
		else std::cout << deadly.alertTimer << std::endl;
	}
	else if (deadly.state == ENEMY_STATE_ID::CHASE) {
		if (deadly.aggroDistance < dist || gm.stealth) {
			deadly.state = ENEMY_STATE_ID::ALERT;
			deadly.alertTimer = ENEMY_ALERT_TIMER;
		}
	}

	if (physics.velocity.x > 0) {
		motion.scale = vec2(abs(motion.scale.x) * -1.f, abs(motion.scale.y));
	}
	else {
		motion.scale = vec2(abs(motion.scale.x), abs(motion.scale.y));
	}

	return;
}