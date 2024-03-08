// internal
#include "physics_system.hpp"
#include "world_init.hpp"
#include <iostream>

// Returns the local bounding coordinates scaled by the current size of the entity
vec2 get_bounding_box(const Motion& motion)
{
	// abs is to avoid negative scale due to the facing direction.
	return { abs(motion.scale.x), abs(motion.scale.y) };
}


bool collides(const Motion& motion1, const Motion& motion2, vec2 at_pos)
{
	// new code
	// center-align the bounding boxes
	vec2 m2_pos = motion2.position;
	vec2 m1_bb = get_bounding_box(motion1), m2_bb = get_bounding_box(motion2);

	// idea: for both bounding boxes, check if any corner is within any of the other bounding boxes
	int m1_minx = at_pos[0] - m1_bb[0] / 2;
	int m1_miny = at_pos[1] - m1_bb[1] / 2;
	int m1_maxx = at_pos[0] + m1_bb[0] / 2;
	int m1_maxy = at_pos[1] + m1_bb[1] / 2;

	int m2_minx = m2_pos[0] - m2_bb[0] / 2;
	int m2_miny = m2_pos[1] - m2_bb[1] / 2;
	int m2_maxx = m2_pos[0] + m2_bb[0] / 2;
	int m2_maxy = m2_pos[1] + m2_bb[1] / 2;

	return (
		m1_minx <= m2_maxx &&
		m1_maxx >= m2_minx &&
		m1_miny <= m2_maxy &&
		m1_maxy >= m2_miny
	);

	// old code
	/*
	vec2 dp = motion1.position - motion2.position;
	float dist_squared = dot(dp,dp);
	const vec2 other_bonding_box = get_bounding_box(motion1) / 2.f;
	const float other_r_squared = dot(other_bonding_box, other_bonding_box);
	const vec2 my_bonding_box = get_bounding_box(motion2) / 2.f;
	const float my_r_squared = dot(my_bonding_box, anglemy_bonding_box);
	const float r_squared = max(other_r_squared, my_r_squared);
	if (dist_squared < r_squared)
		return true;
	return false;
	*/
}

/*

MESH COLLISION SYSTEM
	- the hull is convex, and the vertices are in counter-clockwise order
	- collisions will compose implicit equations based on this
	- any object with motion must also have a collider component

ASSUME ENTITIES BOTH HAVE COLLIDER AND MOTION COMPONENT

*/

bool inCameraRange(Motion& m) {
	Camera& camera = registry.cameras.components[0];
	int margin = 128;
	return m.position.x > camera.position.x - window_width_px / 2 - margin &&
			m.position.x < camera.position.x + window_width_px / 2 + margin &&
			m.position.y > camera.position.y - window_height_px / 2 - margin &&
			m.position.y < camera.position.y + window_height_px / 2 + margin;
}

void draw_hitbox(Entity e, vec2 bbox) {

	Motion& motion = registry.motions.get(e);
	if (inCameraRange(motion)) {
		vec2 topLeft = motion.position - bbox / 2.0f;
		vec2 bottomRight = motion.position + bbox / 2.0f;
		Entity l1 = createLine({ (topLeft.x + bottomRight.x) / 2, topLeft.y }, { bbox.x,-2 });
		Entity l2 = createLine({ topLeft.x, (topLeft.y + bottomRight.y) / 2 }, { -2, bbox.y });
		Entity l3 = createLine({ (topLeft.x + bottomRight.x) / 2, bottomRight.y }, { bbox.x,-2 });
		Entity l4 = createLine({ bottomRight.x, (topLeft.y + bottomRight.y) / 2 }, { -2, bbox.y });
		vec3 color = { 255.f, 255.f, 255.f };
		if (registry.mobs.has(e)) { // Player hitbox: WHITE if on floor, YELLOW if in air.
			Mob& mob = registry.mobs.get(e);
			if (mob.inAir) {
				color = { 255.f, 255.f, 0.f };
			}
		}
		else if (registry.deadlys.has(e)) { // Enemy hitbox: WHITE on idle, BLUE on alert, RED on chase
			if (registry.deadlys.get(e).state == ENEMY_STATE_ID::CHASE) {
				color = { 255.f, 0.f, 0.f };
			}
			else if (registry.deadlys.get(e).state == ENEMY_STATE_ID::ALERT) {
				color = { 0.f, 0.f, 255.f };
			}
			else {
				color = { 255.f, 255.f, 255.f };
			}
		}
		else if (registry.solids.has(e)) { // Floor hitbox: ORANGE default, GREEN collision
			if (registry.collisions.has(e)) {
				color = { 0.f, 255.f, 0.f };
			}
			else {
				color = { 255.f, 127.f, 80.f };
			}
		}
		else {
			color = { 0.f, 0.f, 0.f };
		}
		registry.colors.insert(l1, color);
		registry.colors.insert(l2, color);
		registry.colors.insert(l3, color);
		registry.colors.insert(l4, color);
	}
}

static vec2 apply_affine_transform(vec2 point, Motion& motion, vec2 offset) {
	// rotate
	point = {
		point.x * cos(motion.angle) - point.y * sin(motion.angle),
		point.x * sin(motion.angle) + point.y * cos(motion.angle)
	};
	// scale
	point = {
		abs(motion.scale[0]) * point.x,
		abs(motion.scale[1]) * point.y
	};
	// translate
	point += motion.position + offset;
	return point;
}

static std::vector<vec2> transformHull(Collider collider, Motion translatingMotion, vec2 offset) {
	std::vector<vec2> transformedHull;

	for (vec2 point : collider.hull) {
		transformedHull.push_back(apply_affine_transform({ point[0], point[1] }, translatingMotion, offset));
	}

	return transformedHull;
}

void drawTranslatedHull(Entity colliderEntity) {
	Collider collider = registry.colliders.get(colliderEntity);
	Motion motion = registry.motions.get(colliderEntity);
	
	std::vector<vec2> translatedHull = transformHull(collider, motion, { 0.f, 0.f });
	Entity l1, l2, l3, l4;
	float min_x = INFINITY, min_y = INFINITY, max_x = -INFINITY, max_y = -INFINITY;

	for (uint i = 0; i < translatedHull.size(); i++) {
		vec2 p1 = translatedHull[i], p2;
		if (i == translatedHull.size() - 1) {
			p2 = translatedHull[0];
		}
		else {
			p2 = translatedHull[i + 1];
		}

		vec2 diff = p2 - p1;
		vec2 centre = 0.5f * (p1 + p2);

		float dir = atan2(diff[1], diff[0]);
		float length = sqrtf(diff[0] * diff[0] + diff[1] * diff[1]);

		vec2 pos = translatedHull[i];
		Entity line = createLine(centre, { length, 2. });
		registry.motions.get(line).angle = dir;
	}
}

static bool SATCollidesAt(Entity targetEntity, Entity otherEntity, vec2 collidingOffset) {

	// get components
	auto& collider_registry = registry.colliders;
	auto& motion_registry = registry.motions;

	Collider targetCollider = collider_registry.get(targetEntity);
	Collider otherCollider = collider_registry.get(otherEntity);

	Motion targetMotion = motion_registry.get(targetEntity);
	Motion otherMotion = motion_registry.get(otherEntity);

	std::vector<vec2> targetHull = transformHull(targetCollider, targetMotion, collidingOffset);
	std::vector<vec2> otherHull = transformHull(otherCollider, otherMotion, { 0., 0. });

	// note: use -1 and handle the final face (n - 1, 0) separately

	// check collisions for targetCollider
	// TODO: offset by colliding position

	bool colliding = true;

	for (uint i = 0; i < targetHull.size(); i++) {
		vec2 p1 = targetHull[i], p2;
		if (i == targetHull.size() - 1) {
			p2 = targetHull[0];
		}
		else {
			p2 = targetHull[i + 1];
		}

		float dir;

		bool lineDivides = true;

		for (auto vertex : otherHull) {
			float x = vertex[0], y = vertex[1];
			dir = (p2[1] - p1[1]) * (x - p1[0]) - (p2[0] - p1[0]) * (y - p1[1]); // positive if there is separation
			lineDivides = dir <= 0 ? false : lineDivides;
		}


		colliding = lineDivides ? false : colliding;
		if (lineDivides) break;
	}

	// check collisions for otherCollider

	for (uint i = 0; i < otherHull.size() - 1; i++) {
		vec2 p1 = otherHull[i], p2;
		if (i == otherHull.size() - 1) {
			p2 = otherHull[0];
		}
		else {
			p2 = otherHull[i + 1];
		}

		float dir;

		bool lineDivides = true;

		for (auto vertex : targetHull) {
			float x = vertex[0], y = vertex[1];
			dir = (p2[1] - p1[1]) * (x - p1[0]) - (p2[0] - p1[0]) * (y - p1[1]); // positive if there is separation
			lineDivides = dir <= 0 ? false : lineDivides;
		}

		colliding = lineDivides ? false : colliding;
		if (lineDivides) break;
	}

	return colliding;
}

void stepPlayerMovement(float elapsed_ms) {
	auto& player_registry = registry.players;
	for (uint i = 0; i < player_registry.size(); i++) {
		Entity playerEntity = player_registry.entities[i];

		Player& player = player_registry.get(playerEntity);
		Motion& motion = registry.motions.get(playerEntity);
		Mob& mob = registry.mobs.get(playerEntity);

		if (!player.is_dead) {
			int hdir = player.key_right - player.key_left;

			if (registry.motions.has(playerEntity) && !registry.deathTimers.has(playerEntity)) {

				if (mob.moving = hdir != 0.f) {
					motion.velocity.x = hdir * motion.speed;
					motion.scale[0] = abs(motion.scale[0]) * hdir;
					mob.applyAirDrag = mob.applyGroundDrag = false;
				}
				else {
					mob.applyAirDrag = mob.inAir;
					mob.applyGroundDrag = !mob.inAir;
					mob.dashLeftTest = false;
					mob.dashRightTest = false;
				}

			}
		}
		else {
			//std::cout << "player is dead, physics system should not apply" << std::endl;
			motion.velocity.x = 0;
		}
	}
}

void PhysicsSystem::step(float elapsed_ms)
{
	elapsed_ms = min(elapsed_ms, 16.6666667f);
	stepPlayerMovement(elapsed_ms);
	// Move bug based on how much time has passed, this is to (partially) avoid
	// having entities move at different speed based on the machine.
	auto& motion_registry = registry.motions;
	auto& gravity_registry = registry.gravityEntities;
	auto& mob_registry = registry.mobs;

	// Handle gravity
	for (uint i = 0; i < gravity_registry.size(); i++) {
		// TODO: ADD CHECK FOR COLLISIONS
		float step_seconds = elapsed_ms / 1000.f;
		Entity entity = gravity_registry.entities[i];

		Motion& motion = motion_registry.get(entity);
		Mob& mob = mob_registry.get(entity);

		Gravity& grav = gravity_registry.components[i];


		// make velocity relative to direction of entity
		/*
		if (registry.players.has(entity)) { // Increase gravity when falling to get rid of "floaty" feeling
			if (motion.velocity.y > 0) {
				motion.velocity.y += step_seconds * grav.grav * (motion.fallMultiplier);
			}
			else if (motion.fastFall) {
				motion.velocity.y += step_seconds * grav.grav * (motion.fastFallMultiplier);
			}
			else if (motion.velocity.y < 0 && !motion.goingUp) { // Input for short jump presses
				motion.velocity.y += step_seconds * grav.grav * (motion.lowJumpMultiplier);
			}
			else { // Input for high jump presses
				motion.velocity.y += step_seconds * grav.grav * (motion.highJumpMultiplier);
			}
		}
		else {
			motion.velocity.y += step_seconds * grav.grav;
		}
		*/

		if (motion.velocity.y < 0 && (motion.velocity.y + step_seconds * grav.grav) > 0) {
			//if (registry.players.has(entity)) {
			//	std::cout << "player is going down! " << elapsed_ms << std::endl;
			//}
			mob.falling = true;
		}
		else {
			mob.falling = false;
		}
		motion.velocity.y += step_seconds * grav.grav;
		/*if (registry.players.has(entity)) {
			std::cout << "Velocity y of player is now " << motion.velocity.y << std::endl;
		}*/
		//std::cout << "current y velocity: " << motion.velocity.y << std::endl;
	}
	for(uint i = 0; i< motion_registry.size(); i++)
	{
		// !!! TODO A1: update motion.position based on step_seconds and motion.velocity
		Motion& motion = motion_registry.components[i];

		Entity entity = motion_registry.entities[i];
		if (registry.backgrounds.has(entity)) continue;
		float step_seconds = elapsed_ms / 1000.f;

		// store current actual moving velocity, and accelerate to our target velocity
		vec2 velToMove = motion.velocity;
		if (registry.mobs.has(entity)){
			//if (motion.applyAirDrag) {
			//	motion.velocity.x *= motion.xAirDrag;
			//}
			Mob& mob = registry.mobs.get(entity);

			if (mob.applyGroundDrag) {
				motion.velocity.x *= mob.xFloorDrag;
			}

			if (mob.dashLeftTest) {
				motion.velocity.x *= mob.dashMultiplier;
			}
			if (mob.dashRightTest) {
				motion.velocity.x *= mob.dashMultiplier;
			}


			int dir = (motion.velocity.x > 0) - (motion.velocity.x < 0);

			motion.velocity.x = abs(motion.velocity.x > mob.maxSpeed) ?
				mob.maxSpeed * dir :
				motion.velocity.x;

			// CHECKING BOUNDS

			/*
			if (motion.position.x <= 10.f && (motion.position.x + motion.velocity.x < 0.f)) {
				// std::cout << "LEFT BOUNDARY: PHYSICS" << std::endl;
				motion.velocity.x = 0;
				motion.moving = false;
			}

			if (motion.position.x >= 1260.f && (motion.position.x + motion.velocity.x > 1270.f)) {
				// std::cout << "RIGHT BOUNDARY: PHYSICS" << std::endl;
				motion.velocity.x = 0;
				motion.moving = false;
			}
			*/

			mob.testVar = motion.velocity.x;
		}
		

		vec2 positionBeforeMove = motion.position;

		// check vertical collisions
		vec2 msp = step_seconds * motion.velocity;
		int hsp = (int)msp[0], vsp = (int)msp[1];
		int shsp = (hsp > 0) - (hsp < 0), svsp = (vsp > 0) - (vsp < 0);

		// motion.position += step_seconds * velToMove;

		//////////////////////////////////////////////////
		// COLLISION CODE USING COLLIDERS
		auto& collider_registry = registry.colliders;
		if (!registry.solids.has(entity) && registry.colliders.has(entity) && registry.mobs.has(entity)) {

			Mob& mob = registry.mobs.get(entity);
			mob.on_solid = false;

			for (uint j = 0; j < collider_registry.size(); j++)
			{
				// get the motion component of other object
				Entity entity_j = collider_registry.entities[j];
				Motion motion_j = motion_registry.get(entity_j);
				if (motion_j.position[1] >= motion.position[1] + 256 || motion_j.position[1] <= motion.position[1] - 256) {
					continue;
				}


				// check if the collision is between entity and a solid
				if (registry.solids.has(entity_j) && registry.mobs.has(entity)) {
					// motion.inAir = !SATCollidesAt(entity, entity_j, { motion.position[0], motion.position[1] + 1 });
					
					if (SATCollidesAt(entity, entity_j, { 0., vsp }))
					{
						// if it's a solid, reset to the previous position
						motion.position = positionBeforeMove;
						motion.velocity.y = 0;

						if (registry.players.has(entity)) {
							//std::cout << "player on solid" << std::endl;
							//std::cout << "on the ground, player has y velocity " << motion.velocity.y << std::endl;
							mob.falling = false;
							mob.on_solid = true;
						}

						// while it's not touching the platform, move in the direction of motion towards the platform
						for (int i = 0; i < 2 * vsp; i++) {
							if (SATCollidesAt(entity, entity_j, { 0., svsp })) break;
							motion.position[1] += svsp;
						}
						vsp = 0;
					}

					// if they're colliding at the incremented position:
					if (SATCollidesAt(entity, entity_j, { hsp, 0. }))
					{
						motion.position[0] = positionBeforeMove[0];
						// get the entity it's colliding with
						motion.velocity.x = 0;

						// while it's not touching the platform, move in the direction of motion towards the platform
						for (int i = 0; i < 2 * hsp; i++) {
							if (SATCollidesAt(entity, entity_j, { shsp, 0. })) break;
							motion.position[0] += shsp;
						}
						hsp = 0;
					}
				}
			}
			mob.inAir = vsp != 0;
		}



		// check all other entities in motion registry
		// OLD COLLISION CODE
		/*
		for (uint j = 0; j < motion_registry.components.size(); j++)
		{
			if (i == j) continue;
			// get the motion component of other object
			Motion& motion_j = motion_registry.components[j];
			Entity entity_j = motion_registry.entities[j];
			// check if the collision is not between solids
			if (registry.solids.has(entity_j) && !registry.solids.has(entity)) {
				motion.inAir = !collides(motion, motion_j, { motion.position[0], motion.position[1] + 1 });
				if (collides(motion, motion_j, { motion.position[0], motion.position[1] + vsp }))
				{
					// if it's a solid, reset to the previous position
					motion.position = positionBeforeMove;
					motion.velocity.y = 0;
					vsp = 0;

					// handle reset player on y collision
					if (!motion.moving) {
						motion.dashLeftTest = false;
						motion.dashRightTest = false;
					}
					if (!motion.inAir && motion.jumpHeld) {
						motion.velocity.y = -1300;
						motion.fastFall = false;
						motion.goingUp = true;
						motion.inAir = true;
					}

					// while it's not touching the platform, move in the direction of motion towards the platform
					while (!collides(motion, motion_j, { motion.position[0], motion.position[1] + svsp } )) {
						motion.position[1] += (int) velToMove[1] / abs(velToMove[1]);
					}
				}

				// if they're colliding at the incremented position:
				if (collides(motion, motion_j, { motion.position[0] + hsp, motion.position[1] }))
				{
					motion.position[0] = positionBeforeMove[0];
					// get the entity it's colliding with
					Entity entity_j = motion_registry.entities[j];
					if (registry.solids.has(entity_j) && !registry.solids.has(entity)) {
						// if it's a solid, reset to the previous position
						motion.velocity.x = 0;
						hsp = 0;

						// while it's not touching the platform, move in the direction of motion towards the platform
						while (!collides(motion, motion_j, { motion.position[0] + shsp, motion.position[1] })) {
							motion.position[0] += (int) velToMove[0] / abs(velToMove[0]);
						}
					}
				}
			}
		}
		*/
		motion.position += vec2({ (int)hsp, (int)vsp });
		if (collider_registry.has(entity) && debugging.in_debug_mode && inCameraRange(motion)) {
			drawTranslatedHull(entity);
		}
	}


	// Check for collisions between all moving entities
    ComponentContainer<Collider> &collider_container = registry.colliders;
	for(uint i = 0; i< collider_container.components.size(); i++)
	{
		Entity entity_i = collider_container.entities[i];
		Motion& motion_i = registry.motions.get(entity_i);
		
		// note starting j at i+1 to compare all (i,j) pairs only once (and to not compare with itself)
		for(uint j = i+1; j< collider_container.components.size(); j++)
		{
			Entity ej = registry.colliders.entities[j];
			if (!registry.motions.has(ej)) continue;
			Motion& motion_j = registry.motions.get(ej);

			if (motion_j.position[0] >= motion_i.position[0] + 128 || motion_j.position[0] <= motion_i.position[0] - 128 || 
				motion_j.position[1] >= motion_i.position[1] + 128 || motion_j.position[1] <= motion_i.position[1] - 128) {
				continue;
			}

			if (SATCollidesAt(entity_i, ej, {0., 0.}))
			{
				Entity entity_j = collider_container.entities[j];
				// Create a collisions event
				// We are abusing the ECS system a bit in that we potentially insert muliple collisions for the same entity
				if (!registry.solids.has(entity_i) || !registry.solids.has(entity_j)) {
					registry.collisions.emplace_with_duplicates(entity_i, entity_j);
					registry.collisions.emplace_with_duplicates(entity_j, entity_i);
				}
			}
		}
	}


	//Debug boxes
	for (auto& m : registry.colliders.entities) {
		if (debugging.in_debug_mode && registry.motions.has(m)) {

			draw_hitbox(m, get_bounding_box(registry.motions.get(m)));
		}
	}
}