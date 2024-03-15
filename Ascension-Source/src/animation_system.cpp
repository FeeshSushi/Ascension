// internal
#include "animation_system.hpp"
#include "world_init.hpp"
#include <iostream>

void AnimationSystem::step(float elapsed_ms, RenderSystem& renderer) {
	auto& runAnimationContainer = registry.runAnimations;
	//auto& jumpUpAnimationContainer = registry.jumpUpAnimations;
	auto& renderRequestsContainer = registry.renderRequests;
	auto& deathAnimationContainer = registry.deathAnimations;
	auto& attackAnimationContainer = registry.attackAnimations;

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

	for (Entity entity : attackAnimationContainer.entities) {
		AttackAnimation& attackAnimation = attackAnimationContainer.get(entity);
		if (attackAnimation.currTime >= attackAnimation.frameSpeed) {
			renderRequestsContainer.remove(entity);
			renderRequestsContainer.insert(entity, {
				allEntityRunFrameVectors[attackAnimation.runFrameVectorIndex][attackAnimation.currentFrame],
							EFFECT_ASSET_ID::TEXTURED,
							GEOMETRY_BUFFER_ID::SPRITE
				});
			//end of attack animation cycle, we do not want it to loop
			if (attackAnimation.currentFrame + 1 >= attackAnimation.numFrames) {
				attackAnimationContainer.remove(entity);
				// reset to standing sprite
				renderRequestsContainer.remove(entity);
				renderRequestsContainer.insert(entity, {
					TEXTURE_ASSET_ID::PLAYER,
					EFFECT_ASSET_ID::TEXTURED,
					GEOMETRY_BUFFER_ID::SPRITE
					});
			}
			else {
				attackAnimation.currentFrame++;
				if (attackAnimation.currentFrame == attackAnimation.frameToRenderSwordMesh && registry.players.has(entity)) {
					if (registry.motions.has(entity)) {
						Motion motion = registry.motions.get(entity);
						createDamage(&renderer, { motion.position.x + (motion.scale.x / 2.0), motion.position.y }, { 60, 30 });
					}
				}
			}
			attackAnimation.currTime = 0;
		}
		else {
			attackAnimation.currTime += elapsed_ms;
		}
	}



	//for (Entity entity : jumpUpAnimationContainer.entities) {
	//	JumpUpAnimation& jumpUpAnimation = jumpUpAnimationContainer.get(entity);
	//	if (jumpUpAnimation.currTime >= jumpUpAnimation.frameSpeed) {
	//		/*std::cout << "current frame: " << runAnimation.currentFrame << std::endl;*/
	//		renderRequestsContainer.remove(entity);
	//		renderRequestsContainer.insert(entity, {
	//			allEntityRunFrameVectors[jumpUpAnimation.runFrameVectorIndex][jumpUpAnimation.currentFrame],
	//						EFFECT_ASSET_ID::TEXTURED,
	//						GEOMETRY_BUFFER_ID::SPRITE
	//			});


	//		if (jumpUpAnimation.currentFrame + 1 >= jumpUpAnimation.numFrames) {
	//			jumpUpAnimation.currentFrame = 0;
	//		}
	//		else {
	//			jumpUpAnimation.currentFrame++;
	//		}
	//		jumpUpAnimation.currTime = 0;
	//	}
	//	else {
	//		jumpUpAnimation.currTime += elapsed_ms;
	//	}
	//}

	for (Entity entity : runAnimationContainer.entities) {
		RunAnimation& runAnimation = runAnimationContainer.get(entity);
		if (runAnimation.currTime >= runAnimation.frameSpeed) {
			/*std::cout << "current frame: " << runAnimation.currentFrame << std::endl;*/
			renderRequestsContainer.remove(entity);
			renderRequestsContainer.insert(entity, {
				allEntityRunFrameVectors[runAnimation.runFrameVectorIndex][runAnimation.currentFrame],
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
}