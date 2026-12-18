#pragma once

#include "Types.h"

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

// The touch action bar is a permanently shown column of buttons on the left
// of the tactical view for actions that otherwise need a keyboard or mouse.
// It is only shown while a tactical panel exists and touch input is used.
void AllowTacticalTouchActionBar(bool allow);
void UpdateTacticalTouchActionBar();

// Whether any touch buttons lie on top of the tactical view
bool IsTacticalTouchUIShown();
