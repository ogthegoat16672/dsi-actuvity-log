#include <nds.h>
#include <fat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_GAMES 20
#define SAVE_PATH "sd:/activity_log.txt"

typedef struct {
    char name[32];
    int minutes;
    int plays;
} GameEntry;

GameEntry games[MAX_GAMES];
int gameCount = 0;
int selected = 0;
char statusMsg[64] = "Ready.";

void loadGames() {
    FILE *f = fopen(SAVE_PATH, "r");
    if (!f) {
        strcpy(games[0].name, "Pokemon Platinum"); games[0].minutes = 0; games[0].plays = 0;
        strcpy(games[1].name, "Mario Kart DS");    games[1].minutes = 0; games[1].plays = 0;
        strcpy(games[2].name, "New Super Mario");  games[2].minutes = 0; games[2].plays = 0;
        gameCount = 3;
        return;
    }
    gameCount = 0;
    while (gameCount < MAX_GAMES &&
           fscanf(f, "%31[^|]|%d|%d\n", games[gameCount].name, &games[gameCount].minutes, &games[gameCount].plays) == 3) {
        gameCount++;
    }
    fclose(f);
}

void saveGames() {
    FILE *f = fopen(SAVE_PATH, "w");
    if (!f) {
        strcpy(statusMsg, "Error: Could not write to SD!");
        return;
    }
    for (int i = 0; i < gameCount; i++) {
        fprintf(f, "%s|%d|%d\n", games[i].name, games[i].minutes, games[i].plays);
    }
    fclose(f);
    strcpy(statusMsg, "Saved to sd:/activity_log.txt!");
}

void sortGames() {
    for (int i = 0; i < gameCount - 1; i++) {
        for (int j = i + 1; j < gameCount; j++) {
            if (games[j].minutes > games[i].minutes) {
                GameEntry tmp = games[i];
                games[i] = games[j];
                games[j] = tmp;
            }
        }
    }
}

void drawUI(PrintConsole *top, PrintConsole *bottom) {
    consoleSelect(top);
    consoleClear();
    iprintf("=== DSi ACTIVITY LOG ===\n\n");
    for (int i = 0; i < gameCount; i++) {
        int h = games[i].minutes / 60;
        int m = games[i].minutes % 60;
        iprintf("%s#%d %-16s %3dh %02dm\n", (i == selected ? ">" : " "), i + 1, games[i].name, h, m);
    }

    consoleSelect(bottom);
    consoleClear();
    GameEntry *g = &games[selected];
    int totalH = g->minutes / 60;
    int totalM = g->minutes % 60;
    int avg = (g->plays > 0) ? (g->minutes / g->plays) : 0;

    iprintf("SELECTED: %s\n", g->name);
    iprintf("Play Time:    %dh %02dm\n", totalH, totalM);
    iprintf("Times Played: %d\n", g->plays);
    iprintf("Avg Session:  %dh %02dm\n\n", avg / 60, avg % 60);

    iprintf("--- CONTROLS ---\n");
    iprintf("UP/DOWN : Select Game\n");
    iprintf("RIGHT   : +10 Mins\n");
    iprintf("LEFT    : -10 Mins\n");
    iprintf("R / L   : +1 Hr / -1 Hr\n");
    iprintf("A       : +1 Play Count\n");
    iprintf("X       : Sort by Play Time\n");
    iprintf("START   : Save to SD Card\n\n");
    iprintf("Status: %s\n", statusMsg);
}

int main(void) {
    PrintConsole topScreen, bottomScreen;
    videoSetMode(MODE_0_2D);
    videoSetModeSub(MODE_0_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);

    consoleInit(&topScreen, 3, BgType_Text4bpp, BgSize_T_256x256, 31, 0, true, true);
    consoleInit(&bottomScreen, 3, BgType_Text4bpp, BgSize_T_256x256, 31, 0, false, true);

    if (!fatInitDefault()) {
        consoleSelect(&topScreen);
        iprintf("FAT init failed! Check SD card.\n");
        while (1) swiWaitForVBlank();
    }

    loadGames();
    sortGames();
    drawUI(&topScreen, &bottomScreen);

    while (1) {
        swiWaitForVBlank();
        scanKeys();
        u32 keys = keysDown();
        bool changed = false;

        if (keys & KEY_DOWN)  { selected = (selected + 1) % gameCount; changed = true; }
        if (keys & KEY_UP)    { selected = (selected - 1 + gameCount) % gameCount; changed = true; }
        if (keys & KEY_RIGHT) { games[selected].minutes += 10; changed = true; }
        if (keys & KEY_LEFT)  { if (games[selected].minutes >= 10) games[selected].minutes -= 10; changed = true; }
        if (keys & KEY_R)     { games[selected].minutes += 60; changed = true; }
        if (keys & KEY_L)     { if (games[selected].minutes >= 60) games[selected].minutes -= 60; changed = true; }
        if (keys & KEY_A)     { games[selected].plays += 1; strcpy(statusMsg, "Added +1 play count."); changed = true; }
        if (keys & KEY_X)     { sortGames(); selected = 0; strcpy(statusMsg, "Sorted by play time."); changed = true; }
        if (keys & KEY_START) { saveGames(); changed = true; }

        if (changed) drawUI(&topScreen, &bottomScreen);
    }
    return 0;
}
