#pragma once

#include "common.hpp"
#include "tiny_ecs.hpp"
#include "tiny_ecs_registry.hpp"

class QuestSystem
{
public:
    QuestSystem();

    void init();

    void step(float elapsed_ms);
private:
    Entity manager;
};