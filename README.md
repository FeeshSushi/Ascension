# Ascension
Made by: Johnny Lau, Andy Zhao, Karen Shao, Shirley Qi, Christopher Lew, Kelsey Chua

## What is Ascension?
Ascension is a 2D side-scrolling game where you control Edelynn on her adventure to save her sick sister.

Developed as a academic project for CPSC 427 at the University of British Columbia, we used CMake 3.1+ with C++14 to build this game from scratch. 

## Technical Details
- CMake 3.1+ with C++14 standard
- OpenGL used to render game graphics
- SDL2 used to integrate audio with self-composed music

## Our Journey
### Milestone 1/4:
In our first version of Ascension, we implemented basic sprites, 2D transformations such as sprite flipping and image scaling, and basic physics interpolation. We laid the foundation for our project with our custom Entity Component System. We also implemented the player movement controls, platform/interactable collisions, and simple enemy AI pathfinding algorithms. 

### Milestone 2/4:
We implemented a basic tutorial system to guide the player to learn the game's mechanics and improved on our sprite animations and assets. Our major improvements here was the improvement for our game AI, implementing decision tree AI for our enemies, and mesh-based collision detection using convex hull-wrapping. We also implemented parallax background rendering to increase immersion.

### Milestone 3/4:
We added a progression system in our game, with simple quests that take you around the several biomes and maps. We also added new Enemy types, each with different behaviors, and a combat system to let the player fight back against the enemy. We reworked the physics and movement systems to be more robust with the new additions to our game. 

### Milestone 4/4:
For the final build of our game, we implemented a basic particle system and improved our game assets. We finished with the final polishing of Ascension.


