#pragma once

#include "Types.h"

/** The laptop of Unfinished Business: Jerry breaks its antenna after the
 * crash (quest 24, QUEST_FIX_LAPTOP), and the transmitter that Betty sells
 * fixes it. While it is broken every web site shows the broken link, so
 * nobody can be hired, and the mails of A.I.M. mercs back from a job and the
 * I.M.P. reminder wait for it to work again. laptop.c, Strategic Merc
 * Handler.c, ShopKeeper Interface.c and Overhead.c of the original. Except
 * for IsLaptopBroken(), only call these while Unfinished Business is active. */
namespace UB
{
	/** Has Jerry broken the antenna and the transmitter not been fitted yet?
	 * Always false without Unfinished Business. */
	bool IsLaptopBroken();

	/** The I.M.P. reminder is due while the laptop is broken: it comes once
	 * the laptop works again. Returns whether it has to wait. */
	bool HoldBackImpReminder();

	/** The quest has ended: the mails of the fixed laptop come
	 * (SendQuestMailsOfFixedLaptop), then the ones that waited for it, the
	 * replies of A.I.M. mercs back from a job, the I.M.P. reminder and the
	 * mails on the sectors entered while it was broken (SendSectorMails).
	 * EndQuest(QUEST_FIX_LAPTOP) of the original. */
	void OnLaptopFixed();

	/** The player has bought the item from the dealer. The transmitter from
	 * Betty goes into the laptop instead of the player's hands: returns true
	 * then, and a message box says so in the next frames of the trade screen.
	 * Once it is closed, the laptop works. */
	bool KeepTransmitterFromPlayer(INT8 dealer, UINT16 item);

	/** Every frame of the trade screen: brings up the message about the
	 * transmitter one frame after the purchase, as the original does,
	 * since the purchase can happen inside another message box. */
	void HandleTransmitterMessage();

	/** Where the message about the transmitter is */
	enum class TransmitterMessage { None, Due, Shown };
	TransmitterMessage GetTransmitterMessage();

	/** The trade screen closes. The laptop works if the transmitter was
	 * bought, and the first time after that one of the mercs with the
	 * quotes of Unfinished Business in the sector says so (QUOTE_SPARE2). */
	void OnLeavingTradeScreen();

	/** Has the quote about the fixed laptop come (or nobody been there to
	 * say it)? */
	bool HasLaptopFixedQuoteCome();

	/** A game saved by a version without the broken laptop, after the
	 * landing: the antenna broke at the crash, so quest 24 runs. If a merc
	 * already carries the transmitter, it is in the laptop instead, the
	 * quest is done and nobody says so any more. A save before the landing
	 * needs nothing, the crash breaks the antenna. */
	void BreakLaptopOfOldSave();

	/** All mercs of the player are dead while the laptop is broken: nobody
	 * new can be hired. The map screen tells the player so after a while.
	 * HandleDisplayingOfPlayerLostDialogue of the original, which is called
	 * where a battle has been lost. */
	void CheckWhetherPlayerHasLost();

	/** Every frame of the map screen: the message that the player has lost,
	 * PLAYER_LOST_FRAMES frames after CheckWhetherPlayerHasLost found it so,
	 * as HandleWhenPlayerHasNoMercsAndNoLaptop of the original. */
	void HandlePlayerLostMessage();
	constexpr int PLAYER_LOST_FRAMES = 50;

	/** 0 if the player has not lost, else the frames counted so far, up to
	 * PLAYER_LOST_FRAMES when the message has come */
	int GetPlayerLostFrames();
}
