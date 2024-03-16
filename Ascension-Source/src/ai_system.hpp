#pragma once

#include <vector>

#include "tiny_ecs_registry.hpp"
#include "render_system.hpp"
#include "common.hpp"

class AISystem
{
public:
	void step(float elapsed_ms, RenderSystem& renderer);
	void handleTreeAI(Entity& entity, RenderSystem& renderer);
	void handleBirdAI(Entity& entity, RenderSystem& renderer);
	void handleDiveBirdAI(Entity& entity, RenderSystem& renderer);
};