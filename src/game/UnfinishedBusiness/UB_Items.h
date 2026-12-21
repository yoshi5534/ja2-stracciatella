#pragma once

#include "Item_Types.h"

/** Numbers of items of Unfinished Business that Jagged Alliance 2 uses for
 * other items or leaves empty (Item Types.h of the original). Only meaningful
 * while Unfinished Business is active. */
namespace UB
{
	constexpr UINT16 MERC_UMBRELLA       = __ITEM_70;
	constexpr UINT16 VAL_SILENT          = CREATURE_QUEEN_SPIT;
	constexpr UINT16 HAND_CANNON         = FLAMETHROWER;
	constexpr UINT16 CLIP_CANNON_BALL    = __ITEM_115;
	constexpr UINT16 GL_FLARE            = __ITEM_154;
	constexpr UINT16 CHE_GUEVARA_CANTEEN = __ITEM_332;
	constexpr UINT16 MERC_WRISTWATCH     = __ITEM_333;
}
