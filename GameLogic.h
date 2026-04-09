#ifndef GAMELOGIC_H
#define GAMELOGIC_H

#include "Types.h"

void resetGame();
void createMegaExplosion(float x, float y, int count, SDL_Color color, float maxSpeed, float minSize, float maxSize);
void createVictoryFirework();
void spawnEnemy();
void spawnBoss(int type);

#endif
