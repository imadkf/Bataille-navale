#include <SDL3/SDL.h>
#ifndef RENDER_H
#define RENDER_H
#include "types.h"

void drawGrid(GraphicsContext *gfx, int g[GRID][GRID], int offsetX, int reveal);
void drawTurnScreen(GraphicsContext *gfx, int player);
void drawShipPreview(GraphicsContext *gfx, int shipSize, int vertical);
void drawShipGhost(GraphicsContext *gfx, int grid[GRID][GRID], int mouseX, int mouseY,int shipSize, int vertical);
void placeShipsSDL(GraphicsContext *gfx, Player *p, ShipConfig *config, int playerNum);





#endif