#ifndef MAINMENUSCREEN_H
#define MAINMENUSCREEN_H

#include "ScreenIDs.h"

#include <string_theory/string>


void InitMainMenu(void);
void ClearMainMenu(void);

ScreenID MainMenuScreenHandle(void);

/** The background image the main menu has drawn last, for the self test */
extern ST::string g_mainMenuBackground;

#endif
