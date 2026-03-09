#define SDL_MAIN_HANDLED
#include <stdio.h>
#include <SDL3/SDL.h>

#include "types.h"
#include "random.h"
#include "render.h"
#include "ai.h"
#include "files.h"
#include "utils.h"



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