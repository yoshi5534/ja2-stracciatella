# Unfinished Business, Etappe 5a (Grundlagen für Dialoge, lesbare Spielstände) – Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Die UB-Figurenskripte laufen mit den Kennzeichen, Aktionen und verzögerten Zitaten von UB, und UB-Spielstände ab diesem Teil bleiben in allen späteren Teilen lesbar.

**Architecture:** UB-Kennzeichen 400-431 werden beim Lesen der Skripte nur mit UB nicht mehr abgeschnitten und bekommen Namen; ein UB-Verteiler `UB::DoNPCAction` behandelt die Aktionen 301-310 vor dem JA2-`switch`; verzögerte Söldnerzitate laufen über ein festes Strategieereignis; der Spielstandzustand `ub.*` bekommt eine Migrationskette ab Version 11.

**Tech Stack:** C++20, GoogleTest, Selbsttests

**Spec:** `docs/superpowers/specs/2026-12-13-unfinished-business-design.md` (Etappe 5, Abschnitt 5 Spielstände: „Ab Etappe 5 bleiben sie lesbar“)

## Etappe 5 im Überblick

Fertig ist Etappe 5, wenn die Ziele des Entwurfs erfüllt sind und yoshi5534 die Kampagne unter Linux durchgespielt hat.

| Teil | Inhalt |
|---|---|
| **5a** | Grundlagen für Dialoge, lesbare Spielstände (dieser Plan) |
| 5b | Absturzszene in H7, Jerry, kaputter Laptop, spätere Söldner ohne Hubschrauber |
| 5c | Betty, Raul, Quests 24-26, Quest-Mails, Geschenke von A.I.M./M.E.R.C. |
| 5d | Manuel, Biggens (Bomben, Bezahlung), Tex |
| 5e | Söldner-Zitate und Hinweise (Ventilator, Tor, Tür, Notiz), Morris |
| 5f | Abschiedszitate und Laptop am Ende |
| 5g | Restliche Einträge der Priorität 2 |
| 5h | Durchspielen durch den Nutzer, Fehlerbehebung |

**Entscheidungen des Nutzers (21.12.2026):** Absturzszene mit Jerry und kaputtem Laptop **wie ausgeliefert** (nicht wie im veröffentlichten Quelltext abgeschaltet); Abschied **vollständig** mit Laptop und Enricos Mail; **offensichtliche Fehler des Originals beheben** und dokumentieren; **alle Teile 5a-5g** vor dem Durchspielen.

## Global Constraints

- Branch `feature/unfinished-business`, kein Upstream-PR, `ios-port` nicht mergen, Push nach Abschluss jedes Teils; Commits als `yoshi5534 <yoshi5534@users.noreply.github.com>`; keine Originaldateien und keine Originaltexte im Repo, keine persönlichen Pfade.
- Ohne aktive UB-Mod bleibt JA2 unverändert (Skripte, Kennzeichen > 368 abgeschnitten wie bisher, Aktionen, Ereignisse, Zufallsfolge, Spielstände).
- UB nur über `UB::IsActive()`/`UB::IsEnabledIn()`. Zustand unter `ub.`.
- **Spielstände:** `UB::STATE_VERSION` 11 ist ab 5a die älteste lesbare Version; spätere Teile erhöhen die Version nur mit einem Migrationsschritt; neue `ub.*`-Schlüssel haben Standardwerte.
- Zahlen 1:1 aus UB; offensichtliche Fehler des Originals werden behoben und dokumentiert. `-Werror=narrowing`. Tabs.

## Entscheidungen

1. **Nummern werden jetzt festgelegt** und ändern sich danach nicht mehr (sie stehen im Spielstand): Kennzeichen 400-431 wie im Original, Quest 26 `QUEST_FIND_ANTIQUE_MUSKET_FOR_RAUL`, Strategieereignisse 80 (verzögertes Zitat), 81 („jemand im Sektor“), 82 (Warnung H8), 83 (Enrico-Mail „verstanden“), Pseudo-Zitate `DQ__*` wie im Original, NPC-Aktionen 301-310.
2. **Aktionen in 5a:** Verteiler mit 310 (Handelsfenster öffnen) und 304 (Kennzeichen 413 setzen, Zitate beim Verlassen des Händlermenüs); die übrigen (301-303, 305-309) protokollieren „Teil 5x“ und werden in ihren Teilen gefüllt.
3. **Skripte im Spielstand:** Ein Spielstand speichert die NPC-Skripte. Die Migrationskette bekommt einen Schritt „Skripte neu laden“, damit spätere Teile reparierte Skripte auch in alten Spielständen wirksam machen.
4. **Spielstände von vor 5a** (Version ≤ 10) bleiben abgelehnt (ihre Skripte sind mit abgeschnittenen Kennzeichen gespeichert).

## Review Focus

1. JA2 ohne UB: Kennzeichen > 368 in Skripten weiter abgeschnitten, alle JA2-Aktionen, Ereignisse und Zitate wie vorher.
2. UB: Rudys Eintrag, der Kennzeichen 422 (Ventilator angehalten) verlangt, feuert erst nach dem Anhalten; Bettys „Kaufen/Verkaufen“ öffnet den Laden.
3. Verzögertes Zitat überlebt Speichern und Laden.
4. Spielstand mit `ub.version` 11 lädt; fehlende `ub.*`-Schlüssel bekommen Standardwerte; Version 10 wird abgelehnt.
5. Laden eines Spielstands lädt die Skripte über den neuen Schritt neu, ohne bereits gesagte Einträge zu vergessen.

---

### Task 1: Kennzeichen, Quest 26, UB-Texte

**Files:**
- Modify: `src/game/TacticalAI/NPC.cc` (~133-135 Abschneiden nur ohne UB), `src/game/Strategic/Facts.h`, `src/game/Strategic/Quests.h`, Laden der Skripte beim Spielstand, neue Texte über `GCM->getNewString(NS_…)`
- Create: Selbsttest `dialogue`

- [ ] **Step 1: Failing Selbsttest `dialogue`:** Mit UB tragen geladene Skripte Kennzeichen 400-431 (z. B. Rudy r7 verlangt nicht-422 und setzt 424); Kennzeichen 402 ist beim Spielstart gesetzt (wie `Game Init.c:490`); Quest 26 existiert; ohne UB werden Kennzeichen > 368 weiter abgeschnitten.
- [ ] **Step 2: Umsetzen** (Entscheidung 1).
- [ ] **Step 3: Commit** `Read the facts of Unfinished Business in the NPC scripts`.

### Task 2: UB-Aktionen

**Files:**
- Create: `src/game/UnfinishedBusiness/UB_Dialogue.{h,cc}` (`bool UB::DoNPCAction(UINT8 npc, UINT16 action, UINT8 quote)`)
- Modify: `src/game/Tactical/Interface_Dialogue.cc` (Aufruf vor dem JA2-`switch`), Händlermenü (Zitate beim Verlassen), `HasNpcSaidQuoteBefore`

- [ ] **Step 1: Failing Selbsttest:** Mit UB: Gespräch mit Betty, „Kaufen/Verkaufen“ → Quest 25 beginnt und das Handelsfenster öffnet sich (Review Focus 2); Aktion 304 setzt Kennzeichen 413; Aktionen ohne Inhalt protokollieren und tun sonst nichts. Ohne UB unverändert.
- [ ] **Step 2: Umsetzen** (Entscheidung 2).
- [ ] **Step 3: Commit** `Run the NPC actions of Unfinished Business`.

### Task 3: Verzögerte Zitate und „neue Söldner“

**Files:**
- Modify: `src/game/Strategic/Game_Event_Hook.{h,cc}` (Ereignis 80, reservierte 81-83), `UB_Dialogue.cc` (`UB::DelayedMercQuote`), Helfer für „qualifizierte“ Söldner (Gaston, Stogie, Tex, Biggens, Manuel, I.M.P.) nach `Ja25_Tactical.c:75-340`

- [ ] **Step 1: Failing Tests:** Unit-Tests für die Helfer (wer qualifiziert ist); Selbsttest: ein verzögertes Zitat wird nach der Zeit gesprochen und überlebt Speichern/Laden (Review Focus 3).
- [ ] **Step 2: Umsetzen.**
- [ ] **Step 3: Commit** `Delay merc quotes as in Unfinished Business`.

### Task 4: Lesbare Spielstände, Dokumentation, Abnahme

**Files:**
- Modify: `src/game/UnfinishedBusiness/UnfinishedBusiness.cc` (`AgeOfSave`, Migrationskette), `src/game/SaveLoadGame.cc` (Aufruf nach dem Laden der Zustände), `UB_GameStart.h` (11), `manifest.json` (`0.11.0`), Selbsttests `ubsave-refused`, `saveload`, neuer Migrationstest; `docs/unfinished-business/progress.md`, `README.md`, `naechste-schritte.md`

- [ ] **Step 1: Failing Tests:** Version 10 abgelehnt, 11 lädt; ein Spielstand ohne einen neuen `ub.*`-Schlüssel lädt mit Standardwert; der Schritt „Skripte neu laden“ ersetzt die Skripte, behält aber die „gesagt“-Kennzeichen (Review Focus 4, 5).
- [ ] **Step 2: Umsetzen** (Entscheidungen 3, 4).
- [ ] **Step 3: Dokumentation:** Überblick über Etappe 5 und Nutzerentscheidungen in `naechste-schritte.md`, feste Nummern und Migrationsregeln in `progress.md`, neue Selbsttests im `README.md`.
- [ ] **Step 4: Gesamtabnahme:** voller Build ohne neue Warnungen, `cargo test --workspace`, Unit-Tests, alle Selbsttests mit und ohne UB, ein JA2-Spielstand lädt.
- [ ] **Step 5: Commit** `Keep the saves of Unfinished Business readable`.
