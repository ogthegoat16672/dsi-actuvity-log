#include <nds.h>
#include <fat.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_GAMES 60
#define SAVE_PATH "sd:/activity_log.txt"

typedef struct {
    char name[32];
    int minutes;
    int plays;
} GameEntry;

GameEntry games[MAX_GAMES];
int gameCount = 0;
int selected = 0;
int scrollOffset = 0;
char statusMsg[48] = "Loaded SD library!";

bool gameExists(const char *name) {
    for (int i = 0; i < gameCount; i++) {
        if (strcasecmp(games[i].name, name) == 0) return true;
    }
    return false;
}

void scanFolderForNDS(const char *path) {
    DIR *dir = opendir(path);
    if (!dir) return;
    struct dirent *ent;
    while ((ent = readdir(dir)) != NULL && gameCount < MAX_GAMES) {
        if (ent->d_name[0] == '.') continue;
        char *ext = strrchr(ent->d_name, '.');
        if (ext && strcasecmp(ext, ".nds") == 0) {
            if (strcasestr(ent->d_name, "actuvity") || strcasestr(ent->d_name, "activity")) continue;
            char cleanName[32];
            int len = ext - ent->d_name;
            if (len > 31) len = 31;
            strncpy(cleanName, ent->d_name, len);
            cleanName[len] = '\0';
            if (!gameExists(cleanName)) {
                strcpy(games[gameCount].name, cleanName);
                games[gameCount].minutes = 0;
                games[gameCount].plays = 0;
                gameCount++;
            }
        }
    }
    closedir(dir);
}

void loadGames() {
    FILE *f = fopen(SAVE_PATH, "r");
    gameCount = 0;
    if (f) {
        while (gameCount < MAX_GAMES &&
               fscanf(f, "%31[^|]|%d|%d\n", games[gameCount].name, &games[gameCount].minutes, &games[gameCount].plays) == 3) {
            gameCount++;
        }
        fclose(f);
    }
    // Auto-import any .nds games found on your SD card
    scanFolderForNDS("sd:/roms/nds");
    scanFolderForNDS("sd:/");

    if (gameCount == 0) {
        strcpy(games[0].name, "Press Y to Add Game");
        games[0].minutes = 0;
        games[0].plays = 0;
        gameCount = 1;
    }
}

void saveGames() {
    FILE *f = fopen(SAVE_PATH, "w");
    if (!f) {
        strcpy(statusMsg, "Error: SD write failed!");
        return;
    }
    for (int i = 0; i < gameCount; i++) {
        fprintf(f, "%s|%d|%d\n", games[i].name, games[i].minutes, games[i].plays);
    }
    fclose(f);
    strcpy(statusMsg, "Saved to SD card!");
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

void addCustomGame(PrintConsole *bottom) {
    if (gameCount >= MAX_GAMES) {
        strcpy(statusMsg, "Library full (60 max)!");
        return;
    }
    consoleSelect(bottom);
    consoleClear();
    iprintf("\x1b[36m=== ADD NEW GAME ===\x1b[39m\n\nType game name below & press Enter:\n> ");

    Keyboard *kbd = keyboardDemoInit();
    keyboardShow();
    char input[32] = {0};
    scanf("%31[^\n]", input);
    getchar();
    keyboardHide();

    if (strlen(input) > 0 && !gameExists(input)) {
        strcpy(games[gameCount].name, input);
        games[gameCount].minutes = 0;
        games[gameCount].plays = 0;
        selected = gameCount;
        gameCount++;
        saveGames();
        strcpy(statusMsg, "Added & saved game!");
    } else {
        strcpy(statusMsg, "Cancelled or already exists.");
    }
}

void drawUI(PrintConsole *top, PrintConsole *bottom) {
    // Top Screen: Styled Ranked Leaderboard
    consoleSelect(top);
    consoleClear();
    int totalMins = 0;
    for (int i = 0; i < gameCount; i++) totalMins += games[i].minutes;

    iprintf("\x1b[44;37m  DSi ACTIVITY LOG  |  %3dh %02dm  \x1b[40;39m\n\n", totalMins / 60, totalMins % 60);

    int visibleRows = 18;
    if (selected < scrollOffset) scrollOffset = selected;
    if (selected >= scrollOffset + visibleRows) scrollOffset = selected - visibleRows + 1;

    for (int i = scrollOffset; i < gameCount && i < scrollOffset + visibleRows; i++) {
        int h = games[i].minutes / 60;
        int m = games[i].minutes % 60;
        if (i == selected) {
            iprintf("\x1b[46;30m>#%02d %-16.16s %3dh %02dm\x1b[40;39m\n", i + 1, games[i].name, h, m);
        } else {
            iprintf(" #%02d %-16.16s \x1b[33m%3dh %02dm\x1b[39m\n", i + 1, games[i].name, h, m);
        }
    }

    // Bottom Screen: Game Card & Controls
    consoleSelect(bottom);
    consoleClear();
    GameEntry *g = &games[selected];
    int avg = (g->plays > 0) ? (g->minutes / g->plays) : 0;

    iprintf("\x1b[44;37m      SELECTED SOFTWARE         \x1b[40;39m\n");
    iprintf("\x1b[36m%s\x1b[39m\n\n", g->name);
    iprintf("Total Time:   \x1b[32m%dh %02dm\x1b[39m\n", g->minutes / 60, g->minutes % 60);
    iprintf("Times Played: \x1b[33m%d\x1b[39m\n", g->plays);
    iprintf("Avg Session:  \x1b[36m%dh %02dm\x1b[39m\n\n", avg / 60, avg % 60);

    iprintf("\x1b[44;37m           CONTROLS             \x1b[40;39m\n");
    iprintf("UP/DOWN : Scroll (%d games)\n", gameCount);
    iprintf("LFT/RGT : -10m / +10m\n");
    iprintf("L / R   : -1h  / +1h\n");
    iprintf("A       : +1 Play Count\n");
    iprintf("X       : Rank by Playtime\n");
    iprintf("Y       : Type New Game Name\n");
    iprintf("SELECT  : Delete Selected Game\n");
    iprintf("START   : Save to SD Card\n\n");
    iprintf("\x1b[32m%s\x1b[39m\n", statusMsg);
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

        if (keys & KEY_DOWN)   { selected = (selected + 1) % gameCount; changed = true; }
        if (keys & KEY_UP)     { selected = (selected - 1 + gameCount) % gameCount; changed = true; }
        if (keys & KEY_RIGHT)  { games[selected].minutes += 10; changed = true; }
        if (keys & KEY_LEFT)   { if (games[selected].minutes >= 10) games[selected].minutes -= 10; changed = true; }
        if (keys & KEY_R)      { games[selected].minutes += 60; changed = true; }
        if (keys & KEY_L)      { if (games[selected].minutes >= 60) games[selected].minutes -= 60; changed = true; }
        if (keys & KEY_A)      { games[selected].plays += 1; strcpy(statusMsg, "Added +1 play count."); changed = true; }
        if (keys & KEY_X)      { sortGames(); selected = 0; strcpy(statusMsg, "Ranked by playtime!"); changed = true; }
        if (keys & KEY_Y)      { addCustomGame(&bottomScreen); changed = true; }
        if (keys & KEY_SELECT && gameCount > 1) {
            for (int i = selected; i < gameCount - 1; i++) games[i] = games[i + 1];
            gameCount--;
            if (selected >= gameCount) selected = gameCount - 1;
            strcpy(statusMsg, "Removed game.");
            changed = true;
        }
        if (keys & KEY_START)  { saveGames(); changed = true; }

        if (changed) drawUI(&topScreen, &bottomScreen);
    }
    return 0;
}
