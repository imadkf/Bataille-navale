#define SDL_MAIN_HANDLED
#include <stdio.h>
#include <SDL3/SDL.h>

#define GRID 14
#define CELL 40
#define WIDTH (GRID * CELL * 2)
#define HEIGHT (GRID * CELL)
#define SHIP_COUNT 6
#define TURN_DELAY 500
#define PVP_DELAY 900


typedef struct {
    int grid[GRID][GRID];
    int score;
} Player;

typedef struct {
    int sizes[SHIP_COUNT];
} ShipConfig;

typedef struct {
    int lastHitX;
    int lastHitY;
    int anchorX;
    int anchorY;
    int currentX;
    int currentY;
    int direction;
    int shots[GRID][GRID];
} AIState;

typedef struct {
    int currentPlayer;
    int waitingNextPlayer;
    int waitingDelay;
    int waitingPvPDelay;
    Uint32 lastActionTime;
    Uint32 lastPlayerActionTime;
} GameState;

typedef struct {
    SDL_Window *window;
    SDL_Renderer *renderer;
} GraphicsContext;

/* ---------------- DONNÉES GLOBALES ---------------- */

Player player1, player2;
ShipConfig shipConfig = {
    .sizes = {3, 4, 4, 5, 6, -10}
};
AIState aiState;
GameState gameState;
GraphicsContext graphics;
unsigned int seed = 98765;
int placementMode;

/* ---------------- RANDOM MAISON ---------------- */

int myRand() {
    seed = seed * 1103515245 + 12345;
    return (seed >> 16) & 0x7FFF;
}

/* ---------------- UTILITAIRES ---------------- */

void clearGrid(int g[GRID][GRID]) {
    for (int i = 0; i < GRID; i++)
        for (int j = 0; j < GRID; j++)
            g[i][j] = 0;
}

void initPlayer(Player *p) {
    clearGrid(p->grid);
    p->score = 0;
}

void initAIState(AIState *ai) {
    ai->lastHitX = -1;
    ai->lastHitY = -1;
    ai->anchorX = -1;
    ai->anchorY = -1;
    ai->currentX = -1;
    ai->currentY = -1;
    ai->direction = 0;
    clearGrid(ai->shots);
}

void initGameState(GameState *gs) {
    gs->currentPlayer = 0;
    gs->waitingNextPlayer = 1;
    gs->waitingDelay = 0;
    gs->waitingPvPDelay = 0;
    gs->lastActionTime = 0;
    gs->lastPlayerActionTime = 0;
}

int isAreaFree(int g[GRID][GRID], int x, int y, int width, int height) {
    for (int i = x - 1; i <= x + height; i++) {
        for (int j = y - 1; j <= y + width; j++) {
            if (i < 0 || i >= GRID || j < 0 || j >= GRID)
                continue;
            if (g[i][j] != 0)
                return 0;
        }
    }
    return 1;
}

int canPlaceShip(int g[GRID][GRID], int x, int y, int size, int vertical) {
    int width  = vertical ? 1 : size;
    int height = vertical ? size : 1;

    if (x + height > GRID || y + width > GRID)
        return 0;

    return isAreaFree(g, x, y, width, height);
}

int canPlaceShip5x2Manual(int g[GRID][GRID], int x, int y, int vertical) {
    int width  = vertical ? 2 : 5;
    int height = vertical ? 5 : 2;

    if (x + height > GRID || y + width > GRID)
        return 0;

    return isAreaFree(g, x, y, width, height);
}

void placeShip5x2Manual(int g[GRID][GRID], int x, int y, int shipId, int vertical) {
    int width  = vertical ? 2 : 5;
    int height = vertical ? 5 : 2;

    for (int i = 0; i < height; i++)
        for (int j = 0; j < width; j++)
            g[x + i][y + j] = shipId;
}

void placeShips(int g[GRID][GRID], ShipConfig *config) {
    int shipId = 1;

    for (int s = 0; s < SHIP_COUNT; s++) {
        if (config->sizes[s] > 0) {
            int size = config->sizes[s];
            int placed = 0;

            while (!placed) {
                int vertical = myRand() % 2;
                int width  = vertical ? 1 : size;
                int height = vertical ? size : 1;

                int maxX = GRID - height;
                int maxY = GRID - width;

                int x = myRand() % (maxX + 1);
                int y = myRand() % (maxY + 1);

                if (isAreaFree(g, x, y, width, height)) {
                    for (int i = 0; i < height; i++)
                        for (int j = 0; j < width; j++)
                            g[x + i][y + j] = shipId;
                    placed = 1;
                }
            }
        } else {
            int placed = 0;
            while (!placed) {
                int vertical = myRand() % 2;
                int width  = vertical ? 2 : 5;
                int height = vertical ? 5 : 2;

                int maxX = GRID - height;
                int maxY = GRID - width;

                int x = myRand() % (maxX + 1);
                int y = myRand() % (maxY + 1);

                if (isAreaFree(g, x, y, width, height)) {
                    for (int i = 0; i < height; i++)
                        for (int j = 0; j < width; j++)
                            g[x + i][y + j] = shipId;
                    placed = 1;
                }
            }
        }
        shipId++;
    }
}

int allDestroyed(int g[GRID][GRID]) {
    for (int i = 0; i < GRID; i++)
        for (int j = 0; j < GRID; j++)
            if (g[i][j] > 0)
                return 0;
    return 1;
}

int isShipSunk(int g[GRID][GRID], int shipId) {
    for (int i = 0; i < GRID; i++)
        for (int j = 0; j < GRID; j++)
            if (g[i][j] == shipId)
                return 0;
    return 1;
}

void markShipSunk(int g[GRID][GRID], int shipId) {
    for (int i = 0; i < GRID; i++)
        for (int j = 0; j < GRID; j++)
            if (g[i][j] == -shipId)
                g[i][j] = -200 - shipId;
}

Player* getCurrentPlayer(int mode, GameState *gs) {
    if (mode == 1)
        return (gs->currentPlayer == 0) ? &player1 : &player2;
    return &player1;
}

Player* getOpponent(int mode, GameState *gs) {
    if (mode == 1)
        return (gs->currentPlayer == 0) ? &player2 : &player1;
    return &player2;
}

void showInfoBox(SDL_Window *window, const char *format, int a, int b) {
    char buf[256];
    snprintf(buf, sizeof(buf), format, a, b);
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "Info", buf, window);
}

/* ---------------- AFFICHAGE ---------------- */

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

/* ---------------- IA ---------------- */

void enemyEasy(Player *target, AIState *ai) {
    int x, y;
    do {
        x = myRand() % GRID;
        y = myRand() % GRID;
    } while (ai->shots[x][y]);

    ai->shots[x][y] = 1;

    if (target->grid[x][y] > 0) {
        int shipId = target->grid[x][y];
        target->grid[x][y] = -shipId;

        if (isShipSunk(target->grid, shipId))
            markShipSunk(target->grid, shipId);
    }
    else if (target->grid[x][y] == 0)
        target->grid[x][y] = -99;
}

void enemyMedium(Player *target, AIState *ai) {
    int x, y;

    if (ai->lastHitX != -1) {
        int dx[4] = {-1, 1, 0, 0};
        int dy[4] = {0, 0, -1, 1};

        for (int i = 0; i < 4; i++) {
            x = ai->lastHitX + dx[i];
            y = ai->lastHitY + dy[i];

            if (x >= 0 && x < GRID && y >= 0 && y < GRID && ai->shots[x][y] == 0) {
                ai->shots[x][y] = 1;

                if (target->grid[x][y] > 0) {
                    int shipId = target->grid[x][y];
                    target->grid[x][y] = -shipId;
                    ai->lastHitX = x;
                    ai->lastHitY = y;

                    if (isShipSunk(target->grid, shipId)) {
                        markShipSunk(target->grid, shipId);
                        ai->lastHitX = -1;
                        ai->lastHitY = -1;
                    }
                } else {
                    target->grid[x][y] = -99;
                }
                return;
            }
        }

        ai->lastHitX = -1;
        ai->lastHitY = -1;
    }

    do {
        x = myRand() % GRID;
        y = myRand() % GRID;
    } while (ai->shots[x][y]);

    ai->shots[x][y] = 1;

    if (target->grid[x][y] > 0) {
        int shipId = target->grid[x][y];
        target->grid[x][y] = -shipId;
        ai->lastHitX = x;
        ai->lastHitY = y;

        if (isShipSunk(target->grid, shipId)) {
            markShipSunk(target->grid, shipId);
            ai->lastHitX = -1;
            ai->lastHitY = -1;
        }
    } else {
        target->grid[x][y] = -99;
    }
}

void enemyHard(Player *target, AIState *ai) {
    int dx[5] = {0, -1, 1, 0, 0};
    int dy[5] = {0, 0, 0, -1, 1};
    int x, y;

    if (ai->direction != 0) {
        x = ai->currentX + dx[ai->direction];
        y = ai->currentY + dy[ai->direction];

        if (x >= 0 && x < GRID && y >= 0 && y < GRID && ai->shots[x][y] == 0) {
            ai->shots[x][y] = 1;

            if (target->grid[x][y] > 0) {
                int shipId = target->grid[x][y];
                target->grid[x][y] = -shipId;
                ai->currentX = x;
                ai->currentY = y;

                if (isShipSunk(target->grid, shipId)) {
                    markShipSunk(target->grid, shipId);
                    ai->anchorX = ai->anchorY = -1;
                    ai->currentX = ai->currentY = -1;
                    ai->direction = 0;
                }
            } else {
                target->grid[x][y] = -99;
                ai->currentX = ai->anchorX;
                ai->currentY = ai->anchorY;
                ai->direction = 0;
            }
            return;
        } else {
            ai->currentX = ai->anchorX;
            ai->currentY = ai->anchorY;
            ai->direction = 0;
        }
    }

    if (ai->anchorX != -1) {
        int shotMade = 0;

        for (int dir = 1; dir <= 4 && !shotMade; dir++) {
            x = ai->anchorX + dx[dir];
            y = ai->anchorY + dy[dir];

            if (x >= 0 && x < GRID && y >= 0 && y < GRID && ai->shots[x][y] == 0) {
                ai->shots[x][y] = 1;

                if (target->grid[x][y] > 0) {
                    int shipId = target->grid[x][y];
                    target->grid[x][y] = -shipId;
                    ai->direction = dir;
                    ai->currentX = x;
                    ai->currentY = y;

                    if (isShipSunk(target->grid, shipId)) {
                        markShipSunk(target->grid, shipId);
                        ai->anchorX = ai->anchorY = -1;
                        ai->currentX = ai->currentY = -1;
                        ai->direction = 0;
                    }
                } else {
                    target->grid[x][y] = -99;
                }

                shotMade = 1;
            }
        }

        if (!shotMade) {
            for (int i = 0; i < GRID && !shotMade; i++) {
                for (int j = 0; j < GRID && !shotMade; j++) {
                    if (target->grid[i][j] < 0 && target->grid[i][j] > -99) {
                        for (int dir = 1; dir <= 4 && !shotMade; dir++) {
                            x = i + dx[dir];
                            y = j + dy[dir];
                            if (x >= 0 && x < GRID && y >= 0 && y < GRID && ai->shots[x][y] == 0) {
                                ai->shots[x][y] = 1;

                                if (target->grid[x][y] > 0) {
                                    int shipId = target->grid[x][y];
                                    target->grid[x][y] = -shipId;
                                    ai->anchorX = i;
                                    ai->anchorY = j;
                                    ai->currentX = x;
                                    ai->currentY = y;
                                    ai->direction = dir;

                                    if (isShipSunk(target->grid, shipId)) {
                                        markShipSunk(target->grid, shipId);
                                        ai->anchorX = ai->anchorY = -1;
                                        ai->currentX = ai->currentY = -1;
                                        ai->direction = 0;
                                    }
                                } else {
                                    target->grid[x][y] = -99;
                                }

                                shotMade = 1;
                            }
                        }
                    }
                }
            }
        }

        if (shotMade) return;
    }

    do {
        x = myRand() % GRID;
        y = myRand() % GRID;
    } while (ai->shots[x][y] || (x + y) % 2 != 0);

    ai->shots[x][y] = 1;

    if (target->grid[x][y] > 0) {
        int shipId = target->grid[x][y];
        target->grid[x][y] = -shipId;
        ai->anchorX = x;
        ai->anchorY = y;
        ai->currentX = x;
        ai->currentY = y;
    } else {
        target->grid[x][y] = -99;
    }
}

/* ---------------- FICHIERS / SCORES ---------------- */

void saveScore(const char *filename, const char *playerName, int score) {
    FILE *f = fopen(filename, "a");
    if (!f) {
        printf("Erreur ouverture fichier scores\n");
        return;
    }

    fprintf(f, "%s %d\n", playerName, score);
    fclose(f);
}

void loadScores(const char *filename) {
    FILE *f = fopen(filename, "r");
    char name[50];
    int score;

    if (!f) {
        printf("Aucun fichier de scores trouvé.\n");
        return;
    }

    printf("=== Meilleurs scores ===\n");
    while (fscanf(f, "%49s %d", name, &score) == 2) {
        printf("%s : %d\n", name, score);
    }

    fclose(f);
}

/* ---------------- MAIN ---------------- */

int main() {
    int mode;

    printf("1 : Joueur vs Joueur\n");
    printf("2 : Joueur vs IA (Facile)\n");
    printf("3 : Joueur vs IA (Moyen)\n");
    printf("4 : Joueur vs IA (Difficile)\n");
    printf("Choix : ");
    scanf("%d", &mode);

    if (mode < 1 || mode > 4) {
        printf("Mode invalide. Fin du programme.\n");
        return 1;
    }

    printf("\nChoix du placement des bateaux :\n");
    printf("1 : Placement automatique\n");
    printf("2 : Placement manuel\n");
    printf("Choix : ");
    scanf("%d", &placementMode);
    if (placementMode < 1 || placementMode > 2) {
        printf("Choix invalide. Fin du programme.\n");
        return 1;
    }

    SDL_Init(SDL_INIT_VIDEO);
    seed = SDL_GetTicks();

    graphics.window = SDL_CreateWindow("Bataille Navale", WIDTH, HEIGHT, 0);
    graphics.renderer = SDL_CreateRenderer(graphics.window, NULL);
    SDL_SetWindowPosition(graphics.window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);

    initPlayer(&player1);
    initPlayer(&player2);
    initAIState(&aiState);
    initGameState(&gameState);

    if (placementMode == 1) {
        placeShips(player1.grid, &shipConfig);
        placeShips(player2.grid, &shipConfig);
        if (mode == 1) {
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "Tour",
                "Joueur 1 : vert -- Joueur 2 : rouge \n Joueur 1 commence ! \n Cliquez sur la fenêtre pour continuer...",
                graphics.window);
        } else {
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "Tour",
                "Le joueur commence ! Cliquez sur la fenêtre pour continuer...",
                graphics.window);
        }
    } else {
        if (mode == 1) {
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "Tour",
                "Joueur 1,\nplacez vos bateaux avec clic gauche et V pour changer orientation",
                graphics.window);
            placeShipsSDL(&graphics, &player1, &shipConfig, 0);
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "Tour",
                "Joueur 2,\nplacez vos bateaux avec clic gauche et V pour changer orientation",
                graphics.window);
            placeShipsSDL(&graphics, &player2, &shipConfig, 1);
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "Tour",
                "Joueur 1 : vert -- Joueur 2 : rouge\nJoueur 1 commence !\nCliquez sur la fenêtre pour continuer...",
                graphics.window);
        } else {
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "Tour",
                "Joueur,\nplacez vos bateaux avec clic gauche et V pour changer orientation",
                graphics.window);
            placeShipsSDL(&graphics, &player1, &shipConfig, 0);
            placeShips(player2.grid, &shipConfig);
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "Tour",
                "Joueur commence !\nCliquez sur la fenêtre pour continuer...",
                graphics.window);
        }
    }

    int running = 1;
    SDL_Event e;

    while (running) {
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                if ((gameState.waitingPvPDelay) && mode == 1)
                    break;

                if (gameState.waitingDelay && mode != 1)
                    break;

                if (mode == 1 && gameState.waitingNextPlayer) {
                    gameState.waitingNextPlayer = 0;
                    gameState.currentPlayer = 1 - gameState.currentPlayer;
                    break;
                }

                int mx = e.button.x;
                int my = e.button.y;

                if (mx < GRID * CELL)
                    break;

                int x = my / CELL;
                int y = (mx - GRID * CELL) / CELL;

                Player *target = getOpponent(mode, &gameState);
                Player *current = getCurrentPlayer(mode, &gameState);

                if (target->grid[x][y] == 0) {
                    target->grid[x][y] = -99;
                    current->score -= 5;
                }
                else if (target->grid[x][y] > 0) {
                    int shipId = target->grid[x][y];
                    target->grid[x][y] = -shipId;
                    current->score += 10;

                    if (isShipSunk(target->grid, shipId)) {
                        markShipSunk(target->grid, shipId);
                        current->score += 20;
                    }
                }
                else {
                    break;
                }

                if (mode == 1) {
                    gameState.lastPlayerActionTime = SDL_GetTicks();
                    gameState.waitingPvPDelay = 1;
                } else {
                    gameState.lastActionTime = SDL_GetTicks();
                    gameState.waitingDelay = 1;
                }
            }
        }

        if (gameState.waitingPvPDelay && mode == 1) {
            if (SDL_GetTicks() - gameState.lastPlayerActionTime >= PVP_DELAY) {
                gameState.waitingNextPlayer = 1;
                gameState.waitingPvPDelay = 0;
            }
        }

        if (gameState.waitingDelay && mode != 1) {
            if (SDL_GetTicks() - gameState.lastActionTime >= TURN_DELAY) {
                if (mode == 2) enemyEasy(&player1, &aiState);
                else if (mode == 3) enemyMedium(&player1, &aiState);
                else enemyHard(&player1, &aiState);

                gameState.waitingDelay = 0;
            }
        }

        if (mode == 1) {
            if (allDestroyed(player2.grid)) {
                player1.score += 100;
                player2.score -= 50;
                printf("Victoire du Joueur 1\n");
                SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION,
                    "Résultat", "Victoire du Joueur 1\n", graphics.window);
                break;
            }

            if (allDestroyed(player1.grid)) {
                player2.score += 100;
                player1.score -= 50;
                printf("Victoire du Joueur 2\n");
                SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION,
                    "Résultat", "Victoire du Joueur 2\n", graphics.window);
                break;
            }
        } else {
            if (allDestroyed(player2.grid)) {
                player1.score += 100;
                printf("Victoire du joueur\n");
                SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION,
                    "Résultat", "Victoire du joueur\n", graphics.window);
                break;
            }
            if (allDestroyed(player1.grid)) {
                player1.score -= 50;
                printf("Défaite du joueur\n");
                SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION,
                    "Résultat", "Défaite du joueur\n", graphics.window);
                break;
            }
        }

        SDL_SetRenderDrawColor(graphics.renderer, 0, 0, 0, 255);
        SDL_RenderClear(graphics.renderer);

        if (mode == 1 && gameState.waitingNextPlayer) {
            drawTurnScreen(&graphics, gameState.currentPlayer);
        } else {
            if (mode == 1) {
                Player *current = getCurrentPlayer(mode, &gameState);
                Player *opponent = getOpponent(mode, &gameState);
                drawGrid(&graphics, current->grid, 0, 1);
                drawGrid(&graphics, opponent->grid, GRID * CELL, 0);
            } else {
                drawGrid(&graphics, player1.grid, 0, 1);
                drawGrid(&graphics, player2.grid, GRID * CELL, 0);
            }
        }

        SDL_SetRenderDrawColor(graphics.renderer, 200, 200, 200, 255);
        SDL_RenderLine(graphics.renderer, GRID * CELL - 1, 0, GRID * CELL - 1, HEIGHT);
        SDL_RenderLine(graphics.renderer, GRID * CELL, 0, GRID * CELL, HEIGHT);

        SDL_RenderPresent(graphics.renderer);
        SDL_Delay(16);
    }

    if (mode != 1) {
        printf("Score final du Joueur : %d\n", player1.score);
        showInfoBox(graphics.window, "Score final du Joueur : %d\n", player1.score, player2.score);
    } else {
        printf("Score final du Joueur 1 : %d\n Score final du Joueur 2 : %d ", player1.score, player2.score);
        showInfoBox(graphics.window, "Score final du Joueur 1 : %d\nScore final du Joueur 2 : %d", 
                    player1.score, player2.score);
    }

    char playerName[50];
    printf("Entrez votre nom : ");
    scanf("%49s", playerName);
    saveScore("scores.txt", playerName, player1.score);

    SDL_DestroyRenderer(graphics.renderer);
    SDL_DestroyWindow(graphics.window);
    SDL_Quit();
    return 0;
}