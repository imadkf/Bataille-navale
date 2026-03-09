#include <SDL3/SDL.h>
#include "types.h"
#include "utils.h"
#include "render.h"


void drawGrid(GraphicsContext *gfx, int g[GRID][GRID], int offsetX, int reveal) {
    for (int i = 0; i < GRID; i++) {
        for (int j = 0; j < GRID; j++) {
            SDL_FRect cell = {
                offsetX + j * CELL,
                i * CELL,
                CELL - 1,
                CELL - 1
            };

            if (g[i][j] <= -200)
                SDL_SetRenderDrawColor(gfx->renderer, 0, 0, 0, 255);
            else if (g[i][j] < 0 && g[i][j] != -99)
                SDL_SetRenderDrawColor(gfx->renderer, 220, 30, 30, 255);
            else if (g[i][j] == -99)
                SDL_SetRenderDrawColor(gfx->renderer, 160, 160, 160, 255);
            else if (g[i][j] > 0 && reveal)
                SDL_SetRenderDrawColor(gfx->renderer, 0, 0, 180, 255);
            else
                SDL_SetRenderDrawColor(gfx->renderer, 0, 150, 200, 255);

            SDL_RenderFillRect(gfx->renderer, &cell);
        }
    }
}

void drawTurnScreen(GraphicsContext *gfx, int player) {
    SDL_SetRenderDrawColor(gfx->renderer, 0, 0, 0, 255);
    SDL_RenderClear(gfx->renderer);

    SDL_FRect box = { WIDTH / 4, HEIGHT / 3, WIDTH / 2, HEIGHT / 3 };
    SDL_SetRenderDrawColor(gfx->renderer, 30, 30, 30, 255);
    SDL_RenderFillRect(gfx->renderer, &box);
    SDL_SetRenderDrawColor(gfx->renderer, 255, 255, 255, 255);
    SDL_RenderRect(gfx->renderer, &box);

    SDL_FRect playerRect = { WIDTH / 3, HEIGHT / 2 - 20, WIDTH / 3, 40 };
    if (player == 0) {
        SDL_SetRenderDrawColor(gfx->renderer, 0, 180, 0, 255);
    } else {
        SDL_SetRenderDrawColor(gfx->renderer, 180, 0, 0, 255);
    }
    SDL_RenderFillRect(gfx->renderer, &playerRect);

    SDL_RenderPresent(gfx->renderer);
}

void drawShipPreview(GraphicsContext *gfx, int shipSize, int vertical) {
    SDL_FRect bg = { GRID * CELL, 0, GRID * CELL, HEIGHT };
    SDL_SetRenderDrawColor(gfx->renderer, 10, 10, 10, 255);
    SDL_RenderFillRect(gfx->renderer, &bg);

    int centerX = GRID * CELL + (GRID * CELL) / 2;
    int centerY = HEIGHT / 2;

    int width, height;
    if (shipSize > 0) {
        width  = vertical ? 1 : shipSize;
        height = vertical ? shipSize : 1;
    } else {
        width  = vertical ? 2 : 5;
        height = vertical ? 5 : 2;
    }

    int startX = centerX - (width * CELL) / 2;
    int startY = centerY - (height * CELL) / 2;

    SDL_FRect cell;
    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            cell.x = startX + j * CELL;
            cell.y = startY + i * CELL;
            cell.w = CELL - 2;
            cell.h = CELL - 2;

            SDL_SetRenderDrawColor(gfx->renderer, 180, 180, 180, 255);
            SDL_RenderFillRect(gfx->renderer, &cell);

            SDL_SetRenderDrawColor(gfx->renderer, 0, 0, 0, 255);
            SDL_RenderRect(gfx->renderer, &cell);
        }
    }
}

void drawShipGhost(GraphicsContext *gfx, int grid[GRID][GRID], int mouseX, int mouseY,
                   int shipSize, int vertical) {
    int gx = mouseX / CELL;
    int gy = mouseY / CELL;

    if (gx < 0 || gx >= GRID || gy < 0 || gy >= GRID) return;

    int width, height;
    if (shipSize > 0) {
        width  = vertical ? 1 : shipSize;
        height = vertical ? shipSize : 1;
    } else {
        width  = vertical ? 2 : 5;
        height = vertical ? 5 : 2;
    }

    int valid = 1;
    if (gx + width > GRID || gy + height > GRID) {
        valid = 0;
    } else {
        for (int i = gy - 1; i <= gy + height; i++) {
            for (int j = gx - 1; j <= gx + width; j++) {
                if (i < 0 || i >= GRID || j < 0 || j >= GRID)
                    continue;
                if (grid[i][j] != 0)
                    valid = 0;
            }
        }
    }

    if (valid)
        SDL_SetRenderDrawColor(gfx->renderer, 0, 200, 0, 120);
    else
        SDL_SetRenderDrawColor(gfx->renderer, 200, 0, 0, 120);

    SDL_SetRenderDrawBlendMode(gfx->renderer, SDL_BLENDMODE_BLEND);

    SDL_FRect r;
    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            r.x = (gx + j) * CELL + 1;
            r.y = (gy + i) * CELL + 1;
            r.w = CELL - 2;
            r.h = CELL - 2;
            SDL_RenderFillRect(gfx->renderer, &r);
        }
    }

    SDL_SetRenderDrawBlendMode(gfx->renderer, SDL_BLENDMODE_NONE);
}

void placeShipsSDL(GraphicsContext *gfx, Player *p, ShipConfig *config, int playerNum) {
    int currentShip = 0;
    int vertical = 0;
    SDL_Event e;
    int placing = 1;

    while(placing) {
        SDL_SetRenderDrawColor(gfx->renderer, 20, 20, 20, 255);
        SDL_RenderClear(gfx->renderer);

        drawGrid(gfx, p->grid, 0, 1);

        float mouseXF, mouseYF;
        SDL_GetMouseState(&mouseXF, &mouseYF);
        int mouseX = (int)mouseXF;
        int mouseY = (int)mouseYF;

        drawShipGhost(gfx, p->grid, mouseX, mouseY, config->sizes[currentShip], vertical);
        drawShipPreview(gfx, config->sizes[currentShip], vertical);

        SDL_RenderPresent(gfx->renderer);

        while(SDL_PollEvent(&e)) {
            if(e.type == SDL_EVENT_QUIT) exit(0);
            else if(e.type == SDL_EVENT_KEY_DOWN) {
                if(e.key.scancode == SDL_SCANCODE_V) {
                    vertical = !vertical;
                }
            }
            else if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                int x = e.button.y / CELL;
                int y = e.button.x / CELL;

                if (config->sizes[currentShip] < 0) {
                    if (canPlaceShip5x2Manual(p->grid, x, y, vertical)) {
                        placeShip5x2Manual(p->grid, x, y, currentShip + 1, vertical);
                        currentShip++;
                    } else {
                        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Erreur",
                            "Placement impossible pour le bateau 5x2", gfx->window);
                    }
                } else {
                    if (canPlaceShip(p->grid, x, y, config->sizes[currentShip], vertical)) {
                        for (int i = 0; i < config->sizes[currentShip]; i++) {
                            int nx = x + (vertical ? i : 0);
                            int ny = y + (vertical ? 0 : i);
                            p->grid[nx][ny] = currentShip + 1;
                        }
                        currentShip++;
                    } else {
                        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Erreur",
                            "Placement impossible", gfx->window);
                    }
                }

                if (currentShip >= SHIP_COUNT) {
                    placing = 0;
                    break;
                }
            }
        }
    }
}