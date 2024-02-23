// internal
#include "ai_system.hpp"
#include <iostream>

void AISystem::step(float elapsed_ms)
{
	auto& runAnimationContainer = registry.runAnimations;
	auto& renderRequestsContainer = registry.renderRequests;

	for (Entity entity : runAnimationContainer.entities) {
		RunAnimation& runAnimation = runAnimationContainer.get(entity);
		if (runAnimation.currTime >= elapsed_ms) {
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