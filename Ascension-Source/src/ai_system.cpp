// internal
#include "ai_system.hpp"
#include <iostream>

void AISystem::step(float elapsed_ms)
{
	auto& runAnimationContainer = registry.runAnimations;
	auto& jumpUpAnimationContainer = registry.jumpUpAnimations;
	auto& renderRequestsContainer = registry.renderRequests;

	for (Entity entity : jumpUpAnimationContainer.entities) {
		JumpUpAnimation& jumpUpAnimation = jumpUpAnimationContainer.get(entity);
		if (jumpUpAnimation.currTime >= jumpUpAnimation.frameSpeed) {
			/*std::cout << "current frame: " << runAnimation.currentFrame << std::endl;*/
			renderRequestsContainer.remove(entity);
			renderRequestsContainer.insert(entity, {
				allEntityRunFrameVectors[jumpUpAnimation.runFrameVectorIndex][jumpUpAnimation.currentFrame],
				/*			playerRunFrames[runAnimation.currentFrame],*/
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
}