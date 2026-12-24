#include "Touch_UI.h"
#include "Animation_Control.h"
#include "Button_System.h"
#include "Cursor_Control.h"
#include "Font_Control.h"
#include "Handle_UI.h"
#include "Interface.h"
#include "Interface_Cursors.h"
#include "Interface_Items.h"
#include "Isometric_Utils.h"
#include "Items.h"
#include "Handle_Items.h"
#include "MessageBoxScreen.h"
#include "SaveLoadGame.h"
#include "Overhead.h"
#include "Points.h"
#include "UI_Cursors.h"
#include "RenderWorld.h"
#include "Weapons.h"
#include "Turn_Based_Input.h"
#include "Interactive_Tiles.h"
#include "Message.h"
#include "Text.h"
#include "Interface_Panels.h"
#include "Logger.h"
#include "Soldier_Control.h"
#include "VObject.h"
#include "UB_MainQuest.h"
#include "UnfinishedBusiness.h"

#include <exception>
#include <memory>
#include <string_theory/format>

#define TACTICAL_TOUCH_UI_BUTTON_SIZE 36
// The buttons on the right start a bit above the bottom of the tactical view.
// Directly at the edge a touch meant for the lowest button often hit the map.
#define TACTICAL_TOUCH_UI_RIGHT_LIFT 16


namespace {

// An icon from the game data (or the bundled assets) shown on a touch button
struct TouchIcon {
	const char* file;
	UINT16 index;
};

constexpr TouchIcon ICON_DO{ "cursors/check.sti", 0 };
constexpr TouchIcon ICON_CANCEL{ "cursors/cur_x.sti", 0 };
constexpr TouchIcon ICON_AIM{ "cursors/cur_targ.sti", 0 };
constexpr TouchIcon ICON_FIRE_MODE{ "cursors/cur_bst.sti", 0 };
constexpr TouchIcon ICON_PICK_UP{ "cursors/grabs.sti", 0 };
constexpr TouchIcon ICON_RUN{ "cursors/cur_run.sti", 0 };
constexpr TouchIcon ICON_SQUAD{ "cursors/groupcursor.sti", 0 };
constexpr TouchIcon ICON_STAND{ "cursors/cur_walk.sti", 0 };
constexpr TouchIcon ICON_CROUCH{ "cursors/cur_swat.sti", 0 };
constexpr TouchIcon ICON_PRONE{ "cursors/cur_pron.sti", 0 };
constexpr TouchIcon ICON_CLIMB{ "sti/interface/touch-climb.sti", 0 };
constexpr TouchIcon ICON_LEVEL{ "sti/interface/touch-level.sti", 0 };
constexpr TouchIcon ICON_QUICK_SAVE{ "sti/interface/touch-quick-save.sti", 0 };
constexpr TouchIcon ICON_QUICK_LOAD{ "sti/interface/touch-quick-load.sti", 0 };
constexpr TouchIcon ICON_SWAP{ "cursors/cur_swit.sti", 0 };

// A set of touch buttons that owns the icons shown on them
class TouchButtonSet {
	public:
		~TouchButtonSet() { clear(); }

		GUIButtonRef add(const ST::string& label, TouchIcon const& icon, INT16 x, INT16 y, GUI_CALLBACK callback) {
			SGPVObject* const vo = loadIcon(icon.file);
			// Fall back to the text label if the icon could not be loaded
			GUIButtonRef const b = CreateTextButton(vo ? ST::string() : label, FONT12POINT1, FONT_BLACK, FONT_BLACK, x, y, TACTICAL_TOUCH_UI_BUTTON_SIZE, TACTICAL_TOUCH_UI_BUTTON_SIZE, MSYS_PRIORITY_HIGH, callback);
			if (vo) b->SpecifyIcon(vo, icon.index, -1, -1, TRUE);
			buttons.push_back(b);
			return b;
		}

		void clear() {
			for (auto& button : buttons) {
				RemoveButton(button);
			}
			buttons.clear();
			for (auto& icon : icons) {
				DeleteVideoObject(icon.second);
			}
			icons.clear();
		}

		std::vector<GUIButtonRef> const& all() const { return buttons; }

		// The buttons lie on top of the tactical view. Only dirty buttons are
		// rendered, so without this anything that is redrawn in the view below
		// (e.g. a walking merc) paints over them.
		void markDirty() const {
			for (auto const& button : buttons) {
				MarkAButtonDirty(button);
			}
		}

	private:
		std::vector<GUIButtonRef> buttons;
		std::vector<std::pair<const char*, SGPVObject*>> icons;

		SGPVObject* loadIcon(const char* file) {
			for (auto const& icon : icons) {
				if (icon.first == file) return icon.second;
			}
			try {
				SGPVObject* const vo = AddVideoObjectFromFile(file);
				icons.emplace_back(file, vo);
				return vo;
			} catch (const std::exception& e) {
				SLOGW("Could not load touch UI icon '{}': {}", file, e.what());
				return nullptr;
			}
		}
};

}

// Position of the lowest button on the right of the tactical view
static SGPPoint RightTouchButtonsBottom() {
	return SGPPoint{
		static_cast<UINT16>(gViewportRegion.RegionBottomRightX - TACTICAL_TOUCH_UI_BUTTON_SIZE),
		static_cast<UINT16>(gViewportRegion.RegionBottomRightY - TACTICAL_TOUCH_UI_BUTTON_SIZE - TACTICAL_TOUCH_UI_RIGHT_LIFT)
	};
}

void TacticalTouchUIConfirmCallback(GUI_BUTTON*, UINT32);
void TacticalTouchUICancelCallback(GUI_BUTTON*, UINT32);

// For modifying attacks
void TacticalTouchUIIncreaseAimCallback(GUI_BUTTON*, UINT32);
void TacticalTouchUIBurstCallback(GUI_BUTTON*, UINT32);

// For modifying move
void TacticalTouchUIItemCallback(GUI_BUTTON*, UINT32);
void TacticalTouchUIPickUpCallback(GUI_BUTTON*, UINT32);
void TacticalTouchUIRunCallback(GUI_BUTTON*, UINT32);
void TacticalTouchUISwapCallback(GUI_BUTTON*, UINT32);

class TacticalTouchUI {
	public:
		TacticalTouchUI(TacticalTouchUIMode mode);
		~TacticalTouchUI();
		void changeMode(TacticalTouchUIMode mode);
		void changeCursor(UINT16 const crsr);
		bool isPointerOver() const;
		void markDirty() const { buttons.markDirty(); }
	private:
		TacticalTouchUIMode mode;
		TouchButtonSet buttons;

		void rebuiltButtons();
};

TacticalTouchUI::TacticalTouchUI(TacticalTouchUIMode mode) {
	this->mode = mode;
	rebuiltButtons();
}

TacticalTouchUI::~TacticalTouchUI() {
	buttons.clear();
	SetRenderFlags(RENDER_FLAG_FULL);
}

bool TacticalTouchUI::isPointerOver() const {
	for (auto const& button : buttons.all()) {
		if (button->Area.uiFlags & MSYS_MOUSE_IN_AREA) {
			return true;
		}
	}
	return false;
}

void TacticalTouchUI::changeMode(TacticalTouchUIMode mode) {
	if (this->mode != mode) {
		this->mode = mode;
		// If we change the mode rebuild buttons
		rebuiltButtons();
	}
}

void TacticalTouchUI::changeCursor(UINT16 const crsr) {
	for (auto const& button : buttons.all()) {
		button->SetCursor(crsr);
	}
}

void TacticalTouchUI::rebuiltButtons() {
	buttons.clear();
	SGPPoint const bottom = RightTouchButtonsBottom();
	INT16 const x = bottom.iX;
	INT16 y = bottom.iY;

	buttons.add("Do", ICON_DO, x, y, TacticalTouchUIConfirmCallback);
	y -= TACTICAL_TOUCH_UI_BUTTON_SIZE;
	switch (mode) {
		case TacticalTouchUIMode::ConfirmShoot: {
			buttons.add("Aim", ICON_AIM, x, y, TacticalTouchUIIncreaseAimCallback);
			y -= TACTICAL_TOUCH_UI_BUTTON_SIZE;
			buttons.add("Mode", ICON_FIRE_MODE, x, y, TacticalTouchUIBurstCallback);
			y -= TACTICAL_TOUCH_UI_BUTTON_SIZE;
			break;
		}
		case TacticalTouchUIMode::ConfirmAction: {
			buttons.add("Run", ICON_RUN, x, y, TacticalTouchUIRunCallback);
			y -= TACTICAL_TOUCH_UI_BUTTON_SIZE;
			break;
		}
		case TacticalTouchUIMode::ConfirmTalk:
			buttons.add("Swap", ICON_SWAP, x, y, TacticalTouchUISwapCallback);
			y -= TACTICAL_TOUCH_UI_BUTTON_SIZE;
			break;
		case TacticalTouchUIMode::ConfirmMoveToItems:
			buttons.add("Take", ICON_PICK_UP, x, y, TacticalTouchUIPickUpCallback);
			y -= TACTICAL_TOUCH_UI_BUTTON_SIZE;
			[[fallthrough]];
		case TacticalTouchUIMode::ConfirmMove: {
			// Use the item in hand there. With a weapon that means attacking.
			buttons.add("Use", ICON_AIM, x, y, TacticalTouchUIItemCallback);
			y -= TACTICAL_TOUCH_UI_BUTTON_SIZE;
			buttons.add("Run", ICON_RUN, x, y, TacticalTouchUIRunCallback);
			y -= TACTICAL_TOUCH_UI_BUTTON_SIZE;
			break;
		}
		default:
			break;
	}
	buttons.add("X", ICON_CANCEL, x, y, TacticalTouchUICancelCallback);
}

std::unique_ptr<TacticalTouchUI> gTacticalTouchUI = nullptr;
SGPPoint gLastViewPortCursorPosition = SGPPoint{};

// After the touch UI is closed the pointer is still on the button that was
// touched. Until it moves the cursor stays on the target (see HideTacticalTouchUI).
static bool     gfCursorKeptOnTarget = false;
static SGPPoint gKeptCursorPointerPos = SGPPoint{};

// Are there items to pick up on the tile that was touched?
static bool AreItemsAtCursor() {
	SOLDIERTYPE const* const sel = GetSelectedMan();
	// The hand would steal from an enemy
	if (!sel || guiCurrentCursorGridNo == NOWHERE || gpItemPointer || gUIFullTarget) return false;

	GridNo gridno = guiCurrentCursorGridNo;
	GridNo int_tile_gridno;
	STRUCTURE* structure;
	if (ConditionalGetCurInteractiveTileGridNoAndStructure(&int_tile_gridno, &structure, FALSE)) gridno = int_tile_gridno;
	ITEM_POOL const* const items = GetItemPool(gridno, sel->bLevel);
	return items && IsItemPoolVisible(items);
}

void ShowTacticalTouchUI(TacticalTouchUIMode mode) {
	// Never show touch ui on non-touch devices
	if (!gfIsUsingTouch) return;

	if (mode == TacticalTouchUIMode::ConfirmMove && AreItemsAtCursor()) {
		mode = TacticalTouchUIMode::ConfirmMoveToItems;
	}

	gfCursorKeptOnTarget = false;
	if (gTacticalTouchUI) {
		gTacticalTouchUI->changeMode(mode);
		gTacticalTouchUI->changeCursor(gUICursors[guiCurrentUICursor].usFreeCursorName);
	} else {
		gTacticalTouchUI.reset(new TacticalTouchUI(mode));
		gTacticalTouchUI->changeCursor(gUICursors[guiCurrentUICursor].usFreeCursorName);
	}
	SetManualCursorPos(gLastViewPortCursorPosition);
}

void HideTacticalTouchUI() {
	if (gTacticalTouchUI) {
		bool const pointer_on_ui = gTacticalTouchUI->isPointerOver();
		gTacticalTouchUI.reset();
		if (pointer_on_ui) {
			// Confirmed or cancelled with a button. The pointer is on that button,
			// so letting it count again would move the cursor away from the target
			// onto the button. In realtime the cursor is still used while the merc
			// raises the weapon. Keep the cursor on the target until the pointer
			// moves (see UpdateTacticalTouchActionBar).
			SetManualCursorPos(gLastViewPortCursorPosition);
			gfCursorKeptOnTarget = true;
			gKeptCursorPointerPos = GetMousePos();
		} else {
			ClearManualCursorPos();
		}
	}
}

// Let the pointer count again once it was moved after the touch UI was closed
static void ReleaseCursorKeptOnTarget() {
	if (!gfCursorKeptOnTarget) return;
	SGPPoint const pointer = GetMousePos();
	if (pointer.iX == gKeptCursorPointerPos.iX && pointer.iY == gKeptCursorPointerPos.iY) return;
	gfCursorKeptOnTarget = false;
	ClearManualCursorPos();
}

bool IsPointerOnTacticalTouchUI() {
	if (!gTacticalTouchUI) {
		return false;
	}
	return gTacticalTouchUI->isPointerOver();
}

void RegisterViewPortPointerPosition(INT16 x, INT16 y) {
	gLastViewPortCursorPosition.iX = x;
	gLastViewPortCursorPosition.iY = y;
}

// With a mouse the cursor turns into the reload cursor when the weapon in hand
// is empty, and clicking reloads it (see HandleUIReloading). With touch input
// the attack is confirmed with the touch UI button instead, which tried to
// fire the empty weapon, so there was no way to reload it but the inventory.
// Reload instead when there is ammo for it. Returns whether it was handled.
static bool ReloadFromTouchIfEmpty(SOLDIERTYPE* const s) {
	if (EnoughAmmo(s, FALSE, HANDPOS)) return false;
	if (FindAmmoToReload(s, HANDPOS, NO_SLOT) == NO_SLOT) return false;

	if (EnoughPoints(s, GetAPsToAutoReload(s), 0, TRUE)) {
		AutoReload(s);
		gfUIForceReExamineCursorData = TRUE;
	}
	return true;
}

void TacticalTouchUIConfirmCallback(GUI_BUTTON*, UINT32 reason) {
	if (reason & MSYS_CALLBACK_REASON_POINTER_UP) {
		auto const& selected = GetSelectedMan();

		if (guiCurrentCursorGridNo == NOWHERE || selected == NULL) return;

		if ( gpItemPointer != NULL ) {
			if ( HandleItemPointerClick( guiCurrentCursorGridNo ) )
			{
				// getout of mode
				EndItemPointer( );

				guiPendingOverrideEvent = A_CHANGE_TO_MOVE;
			}
		} else {
			switch( gCurrentUIMode )
			{
				case CONFIRM_MOVE_MODE: {
					auto returnCode = HandleMoveModeInteractiveClick(guiCurrentCursorGridNo);
					if (gTacticalStatus.uiFlags & INCOMBAT) {
						if ( returnCode == -2 )
						{
							if ( SelectedMercCanAffordMove(  )  )
							{
								guiPendingOverrideEvent = C_MOVE_MERC;
							}
						}
						else if ( returnCode == 0 )
						{
							if ( gsCurrentActionPoints == 0 )
							{
								ScreenMsg( FONT_MCOLOR_LTYELLOW, MSG_UI_FEEDBACK, TacticalStr[ NO_PATH ] );
							}
							else if ( SelectedMercCanAffordMove(  )  )
							{
								const BOOLEAN fResult = UIOKMoveDestination(selected, guiCurrentCursorGridNo);
								if (fResult == 1)
								{
									// ATE: CHECK IF WE CAN GET TO POSITION
									// Check if we are not in combat
									if ( gsCurrentActionPoints == 0 )
									{
										ScreenMsg(FONT_MCOLOR_LTYELLOW, MSG_UI_FEEDBACK, TacticalStr[NO_PATH]);
									}
									else
									{
										guiPendingOverrideEvent = C_MOVE_MERC;
									}
								}
								else if (fResult == 2)
								{
									ScreenMsg(FONT_MCOLOR_LTYELLOW, MSG_UI_FEEDBACK, TacticalStr[NOBODY_USING_REMOTE_STR]);
								}
							}
						}
					} else {
						if (returnCode == -2) {
							BeginDisplayTimedCursor(GetInteractiveTileCursor( guiCurrentUICursor, TRUE ), 300);

							if (selected->usAnimState != RUNNING)
							{
								guiPendingOverrideEvent = C_MOVE_MERC;
							}
							else if (GetCurInteractiveTile() != NULL)
							{
								selected->fUIMovementFast = TRUE;
								guiPendingOverrideEvent = C_MOVE_MERC;
							}
						} else if (returnCode == 0) {
							if (UIOKMoveDestination(selected, guiCurrentCursorGridNo) == 1)
							{
								if ( gsCurrentActionPoints != 0 )
								{
									guiPendingOverrideEvent = C_MOVE_MERC;
								}
							}
						}
					}
					break;
				}
				case CONFIRM_ACTION_MODE:
					if (ReloadFromTouchIfEmpty(selected)) break;
					guiPendingOverrideEvent = CA_MERC_SHOOT;
					break;
				case LOOKCURSOR_MODE:
					guiPendingOverrideEvent = LC_LOOK;
					break;
				case TALKCURSOR_MODE:
					if ( HandleTalkInit( ) )
					{
						guiPendingOverrideEvent = TA_TALKINGMENU;
					}
					break;
				case HANDCURSOR_MODE:
					HandleHandCursorClick( guiCurrentCursorGridNo, &guiPendingOverrideEvent );
				default:
					break;
			}
		}
	}
}

void TacticalTouchUISwapCallback(GUI_BUTTON*, UINT32 reason) {
	if (!(reason & MSYS_CALLBACK_REASON_POINTER_UP)) return;
	// Same as double tapping the civilian
	if (HandleTouchQuickExchange()) guiPendingOverrideEvent = A_CHANGE_TO_MOVE;
}

void TacticalTouchUICancelCallback(GUI_BUTTON*, UINT32 reason) {
	if (reason & MSYS_CALLBACK_REASON_POINTER_UP) {
		// An item in hand would lock most of the interface
		CancelItemPointer();
		ForgetTouchAttack();
		ResetCurrentCursorTarget();
		guiPendingOverrideEvent = I_CHANGE_TO_IDLE;
	}
}

void TacticalTouchUIIncreaseAimCallback(GUI_BUTTON*, UINT32 reason) {
	if (reason & MSYS_CALLBACK_REASON_POINTER_UP) {
		auto const& selected = GetSelectedMan();

		if (guiCurrentCursorGridNo == NOWHERE || selected == NULL) return;

		HandleRightClickAdjustCursor(selected, guiCurrentCursorGridNo);
	}
}

void TacticalTouchUIBurstCallback(GUI_BUTTON*, UINT32 reason) {
	if (reason & MSYS_CALLBACK_REASON_POINTER_UP) {
		auto const& selected = GetSelectedMan();

		if (guiCurrentCursorGridNo == NOWHERE || selected == NULL) return;

		ChangeWeaponMode(selected);
	}
}

void TacticalTouchUIItemCallback(GUI_BUTTON*, UINT32 reason) {
	if (reason & MSYS_CALLBACK_REASON_POINTER_UP) {
		auto const& sel = GetSelectedMan();

		if (sel == NULL || gpItemPointer != NULL) return;

		guiPendingOverrideEvent = A_ON_TERRAIN;
	}
}

void TacticalTouchUIPickUpCallback(GUI_BUTTON*, UINT32 reason) {
	if (reason & MSYS_CALLBACK_REASON_POINTER_UP) {
		if (AreItemsAtCursor()) HandleHandCursorClick(guiCurrentCursorGridNo, &guiPendingOverrideEvent);
	}
}

void TacticalTouchUIRunCallback(GUI_BUTTON*, UINT32 reason) {
	if (reason & MSYS_CALLBACK_REASON_POINTER_UP) {
		auto const& sel = GetSelectedMan();

		if (guiCurrentCursorGridNo == NOWHERE || sel == NULL) return;

		HandleRunFromUIKeys();
	}
}


// ---------------------------------------------------------------------------
// Touch action bar

static void TouchActionSquadCallback(GUI_BUTTON*, UINT32 reason) {
	if (!(reason & MSYS_CALLBACK_REASON_POINTER_UP)) return;
	SOLDIERTYPE const* const sel = GetSelectedMan();
	if (sel) SelectSquadOfMerc(*sel);
}

static void ChangeStanceFromTouch(UINT8 const anim_height) {
	if (!GetSelectedMan()) return;
	gfPlotNewMovement = TRUE;
	HandleStanceChangeFromUIKeys(anim_height);
}

static void TouchActionStandCallback(GUI_BUTTON*, UINT32 reason) {
	if (reason & MSYS_CALLBACK_REASON_POINTER_UP) ChangeStanceFromTouch(ANIM_STAND);
}

static void TouchActionCrouchCallback(GUI_BUTTON*, UINT32 reason) {
	if (reason & MSYS_CALLBACK_REASON_POINTER_UP) ChangeStanceFromTouch(ANIM_CROUCH);
}

static void TouchActionProneCallback(GUI_BUTTON*, UINT32 reason) {
	if (reason & MSYS_CALLBACK_REASON_POINTER_UP) ChangeStanceFromTouch(ANIM_PRONE);
}

static void TouchActionClimbCallback(GUI_BUTTON*, UINT32 reason) {
	if (reason & MSYS_CALLBACK_REASON_POINTER_UP && GetSelectedMan()) ClimbUpOrDown();
}

static void TouchActionLevelCallback(GUI_BUTTON*, UINT32 reason) {
	// Like the TAB key: no level change with an item in hand
	if (reason & MSYS_CALLBACK_REASON_POINTER_UP && !gpItemPointer &&
		!(gTacticalStatus.uiFlags & ENGAGED_IN_CONV)) UIHandleChangeLevel(NULL);
}

// Unfinished Business: from the missile switch on nobody saves or loads, the
// interface is locked for most of the end but not in every frame
static bool IsQuickSaveLoadLocked() {
	return UB::IsActive() && UB::IsEndingUnderway();
}

static void TouchActionQuickSaveCallback(GUI_BUTTON*, UINT32 reason) {
	if (reason & MSYS_CALLBACK_REASON_POINTER_UP && !IsQuickSaveLoadLocked()) QuickSaveFromTactical();
}

static void QuickLoadMessageBoxCallback(MessageBoxReturnValue const answer) {
	if (answer == MSG_BOX_RETURN_YES) QuickLoadFromTactical();
}

static void TouchActionQuickLoadCallback(GUI_BUTTON*, UINT32 reason) {
	if (!(reason & MSYS_CALLBACK_REASON_POINTER_UP)) return;
	if (gTacticalStatus.uiFlags & ENGAGED_IN_CONV) return;
	if (IsQuickSaveLoadLocked()) return;

	// Unlike the keyboard shortcut a button is easily touched by accident
	ST::string const text = ST::format("{}: {}. {}", zSaveLoadText[SLG_LOAD_GAME], GetQuickSaveName(), zSaveLoadText[SLG_SAVED_GAME_CONTINUE_ANYWAYS]);
	DoMessageBox(MSG_BOX_BASIC_STYLE, text, GAME_SCREEN, MSG_BOX_FLAG_YESNO, QuickLoadMessageBoxCallback, NULL);
}

namespace {

class TacticalTouchActionBar {
	public:
		TacticalTouchActionBar() {
			auto const x = gViewportRegion.RegionTopLeftX;
			auto y = gViewportRegion.RegionBottomRightY - TACTICAL_TOUCH_UI_BUTTON_SIZE;
			auto const next = [&y]() { auto const current = y; y -= TACTICAL_TOUCH_UI_BUTTON_SIZE; return current; };

			level  = buttons.add("Level", ICON_LEVEL,  x, next(), TouchActionLevelCallback);
			climb  = buttons.add("Climb", ICON_CLIMB,  x, next(), TouchActionClimbCallback);
			prone  = buttons.add("Prone", ICON_PRONE,  x, next(), TouchActionProneCallback);
			crouch = buttons.add("Crch",  ICON_CROUCH, x, next(), TouchActionCrouchCallback);
			stand  = buttons.add("Stand", ICON_STAND,  x, next(), TouchActionStandCallback);
			squad  = buttons.add("Squad", ICON_SQUAD,  x, next(), TouchActionSquadCallback);

			// Saving and loading are kept apart from the actions at the top of the
			// view, so that they are not touched by accident
			INT16 const top = gViewportRegion.RegionTopLeftY;
			save   = buttons.add("Save", ICON_QUICK_SAVE, x, top, TouchActionQuickSaveCallback);
			load   = buttons.add("Load", ICON_QUICK_LOAD, x, top + TACTICAL_TOUCH_UI_BUTTON_SIZE, TouchActionQuickLoadCallback);
		}

		~TacticalTouchActionBar() {
			buttons.clear();
			SetRenderFlags(RENDER_FLAG_FULL);
		}

		void update() {
			buttons.markDirty();
			SOLDIERTYPE const* const sel = GetSelectedMan();
			bool const has_merc = sel != NULL;
			bool const in_combat = (gTacticalStatus.uiFlags & INCOMBAT) != 0;
			// Nothing to do while somebody talks, e.g. during a cutscene
			bool const talking = (gTacticalStatus.uiFlags & ENGAGED_IN_CONV) != 0;
			bool const can_act = has_merc && !talking;
			setEnabled(squad, can_act && !in_combat);
			setEnabled(stand, can_act);
			setEnabled(crouch, can_act);
			setEnabled(prone, can_act);
			setEnabled(climb, can_act);
			setEnabled(level, !talking);
			bool const save_load = !IsQuickSaveLoadLocked();
			setEnabled(save, save_load);
			setEnabled(load, save_load);
			// Shown pressed while the upper level is viewed, like the panel button
			setToggled(level, gsInterfaceLevel > 0);
		}

	private:
		TouchButtonSet buttons;
		GUIButtonRef squad, stand, crouch, prone, climb, level, save, load;

		static void setEnabled(GUIButtonRef const& b, bool const enabled) {
			if (b->Enabled() != enabled) EnableButton(b, enabled);
		}

		static void setToggled(GUIButtonRef const& b, bool const on) {
			if (b->Clicked() == on) return;
			if (on) b->uiFlags |= BUTTON_CLICKED_ON; else b->uiFlags &= ~BUTTON_CLICKED_ON;
			b->uiFlags |= BUTTON_DIRTY;
		}
};

// While an item is in hand most buttons and the other mercs can't be used, and
// dropping or giving it away may need more action points than there are left.
// With touch input there is no other obvious way to put it back.
class TacticalTouchPutBackButton {
	public:
		TacticalTouchPutBackButton() {
			// Same place as the confirm button of the touch UI
			SGPPoint const bottom = RightTouchButtonsBottom();
			buttons.add("X", ICON_CANCEL, bottom.iX, bottom.iY, TacticalTouchUICancelCallback);
		}

		~TacticalTouchPutBackButton() {
			buttons.clear();
			SetRenderFlags(RENDER_FLAG_FULL);
		}

		void markDirty() const { buttons.markDirty(); }

	private:
		TouchButtonSet buttons;
};

bool gfTouchActionBarAllowed = false;
std::unique_ptr<TacticalTouchActionBar> gTouchActionBar;
std::unique_ptr<TacticalTouchPutBackButton> gTouchPutBackButton;

}

void AllowTacticalTouchActionBar(bool const allow) {
	gfTouchActionBarAllowed = allow;
	// The touch buttons are placed relative to the viewport of the current
	// panel, so rebuild them when the panel changes. Otherwise they would end
	// up below the (bigger) bottom panel after switching panels (#2488).
	gTouchActionBar.reset();
	gTouchPutBackButton.reset();
	HideTacticalTouchUI();
}

bool IsTacticalTouchUIShown() {
	return gTacticalTouchUI || gTouchActionBar || gTouchPutBackButton;
}

void UpdateTacticalTouchActionBar() {
	ReleaseCursorKeptOnTarget();
	if (gTacticalTouchUI) gTacticalTouchUI->markDirty();
	if (!gfTouchActionBarAllowed || !gfIsUsingTouch) return;
	if (!gTouchActionBar) gTouchActionBar = std::make_unique<TacticalTouchActionBar>();
	gTouchActionBar->update();

	// The buttons for confirming something have a cancel button of their own
	if (gpItemPointer && !gTacticalTouchUI) {
		if (!gTouchPutBackButton) gTouchPutBackButton = std::make_unique<TacticalTouchPutBackButton>();
		gTouchPutBackButton->markDirty();
	} else {
		gTouchPutBackButton.reset();
	}
}
