#include "../engine/app.h"

extern const App app_menu;
extern const App app_files;
extern const App app_gpio;
extern const App app_dino;
extern const App app_snake;
extern const App app_pong;
extern const App app_selftest;
extern const App app_about;

const App* const g_apps[] = {
    &app_menu,
    &app_files,
    &app_gpio,
    &app_dino,
    &app_snake,
    &app_pong,
    &app_selftest,
    &app_about,
};

const App* const* app_registry(int* count) {
    *count = (int)(sizeof(g_apps) / sizeof(g_apps[0]));
    return g_apps;
}
