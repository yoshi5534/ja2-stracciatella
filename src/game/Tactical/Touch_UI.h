#pragma once

#include "Types.h"

enum class TacticalTouchUIMode {
	ConfirmMove,
	ConfirmAction,
	ConfirmShoot,
};

void ShowTacticalTouchUI(TacticalTouchUIMode mode);

void HideTacticalTouchUI();

bool IsPointerOnTacticalTouchUI();

void RegisterViewPortPointerPosition(INT16 x, INT16 y);

// Set by the touch action bar: show the line of sight / cover display like
// holding the END / DELETE key
extern bool gfTouchShowLineOfSight;
extern bool gfTouchShowCover;

// The touch action bar is a permanently shown column of buttons on the left
// of the tactical view for actions that otherwise need a keyboard or mouse.
// It is only shown while a tactical panel exists and touch input is used.
void AllowTacticalTouchActionBar(bool allow);
void UpdateTacticalTouchActionBar();
