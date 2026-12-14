#pragma once

#include "Types.h"
#include "JA2Types.h"

enum class TacticalTouchUIMode {
	ConfirmMove,
	ConfirmMoveToItems, // Like ConfirmMove, and there are items to pick up
	ConfirmAction,
	ConfirmShoot,
	ConfirmTalk, // Talking to someone who could also swap places with the merc
};

void ShowTacticalTouchUI(TacticalTouchUIMode mode);

void HideTacticalTouchUI();

bool IsPointerOnTacticalTouchUI();

void RegisterViewPortPointerPosition(INT16 x, INT16 y);

// Set by the touch action bar: show the line of sight / cover display like
// holding the END / DELETE key
extern bool gfTouchShowLineOfSight;
extern bool gfTouchShowCover;
// The tile the touch line of sight / cover display is shown for: the tapped
// destination while it waits for confirmation, otherwise the position of the
// selected merc. The keyboard version uses the tile below the cursor, but with
// touch input the cursor is below the button that was just tapped.
GridNo GetTouchDisplayGridNo();

// The touch action bar is a permanently shown column of buttons on the left
// of the tactical view for actions that otherwise need a keyboard or mouse.
// It is only shown while a tactical panel exists and touch input is used.
void AllowTacticalTouchActionBar(bool allow);
void UpdateTacticalTouchActionBar();
