#ifndef FILES_H
#define FILES_H
#include "types.h"

void saveScore(const char *filename, const char *playerName, int score);
void loadScores(const char *filename);


#endif