# Unfinished Business, Etappe 5f (Abschied und Laptop am Ende) – Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Das Ende spielt wie ausgeliefert: 2 s nach dem Einblenden von K16 verabschieden sich die Söldner (erst die mit den Sprüchen von UB, dann alle), danach öffnet sich der Laptop mit einer von sechs Glückwunsch-Mails Enricos, gewählt nach Miguel und Manuel. Ist der Laptop noch kaputt, folgt gleich der Abspann, der mit dem Text aus `NOLAPTOP.EDT` beginnt und in den gewöhnlichen Abspann übergeht.

**Architecture:** Ein neues UB-Modul `UB_EndGame` (Abschiedszeilen, Sprecher, Wahl der Mail, Merker „Laptop war am Ende kaputt“). `End_Game.cc` ruft nach den 2 s in K16 `UB::SayGoodbyes()` statt den Abspann; ein Dialogereignis am Ende der Warteschlange entscheidet zwischen Laptop und Abspann. `Laptop.cc` und `Credits.cc` bekommen nur Zweige hinter `UB::IsActive()`. Kein neuer Spielstandzustand: Vom Schalter an lässt sich nicht speichern (`UB::IsEndingUnderway()`, seit 3c), alles Neue ist flüchtig. `STATE_VERSION` bleibt 15.

**Tech Stack:** C++20, GoogleTest, Selbsttests

**Spec:** `docs/superpowers/specs/2026-12-13-unfinished-business-design.md` (Etappe 5); Überblick und Nutzerentscheidungen im Plan von 5a (D3: Abschied vollständig, mit Laptop, sechs Mails und NOLAPTOP-Abspann), Spielstandregeln in `docs/unfinished-business/progress.md` (5a, Regeln 1-5), Ende seit 3c/3d in `progress.md` („Etappe 3c“, Entscheidungen 5-7), offene Punkte in `naechste-schritte.md` („Offene Punkte aus 5a“: „In 5f die 2 Sekunden des Endes prüfen“; „Offene Punkte aus Etappe 3“; „Offene Punkte aus 5e“: Spruch ohne Gesicht).

**Vorlage (ausgelieferte Fassung):** `Tactical/End Game.c` (522-718), `Tactical/Interface Dialogue.c` (5252-5258), `Tactical/Dialogue Control.c` (1236-1256), `Tactical/Ja25_Tactical.c` (75-92, 1622-1669), `Tactical/Faces.c` (1303-1307), `Laptop/laptop.c` (1095-1110, 2450-2465), `Laptop/email.h` (64-90), `Credits.c` (76-80, 252, 565-585, 980-1010, 1410-1422), `gamescreen.c` (850-865). Vergleichscommits: PATCH134 e413c286 und ca2beb4f, PATCH140 05b0fc15.

## Global Constraints

- Ohne aktive UB-Mod bleibt JA2 unverändert.
- UB nur über `UB::IsActive()`/`UB::IsEnabledIn()`.
- Spielstände ab Version 11 bleiben lesbar (Migration, nie Ablehnung älterer ≥11); neue ub.*-Schlüssel mit Standardwerten.
- Zahlen 1:1 aus UB; offensichtliche Fehler des Originals beheben und in progress.md dokumentieren.
- Keine Originaltexte im Repo (Strings aus den UB-Daten laden), keine persönlichen Pfade in Docs.
- Tabs.
- Commits als yoshi5534 <yoshi5534@users.noreply.github.com> mit Trailer "Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>".
- Vor iOS-relevantem Code: -Werror=narrowing.
- Wie 5a-5e: Branch `feature/unfinished-business`, kein Upstream-PR, `ios-port` nicht mergen, Push nach Abschluss. Kein Import (Nutzerentscheidung 2026-12-20): Fakt 414 `FACT_PLAYER_IMPORTED_SAVE_MIGUEL_DEAD` ist immer falsch, Miguel lebt also immer.
- Ein Fehler, der auch reines JA2 trifft, kommt in einen eigenen Commit (er wird nach `ios-port` übernommen) und in progress.md unter „Fehler von JA2, hier behoben“.
- Selbsttests: `tools/selftest.sh <build> <ja2-dir> <ub-data|-> <test>`. Sprüche werden übersprungen (`InternalShutupaYoFace(gpCurrentTalkingFace, TRUE)`, wenn `gpCurrentTalkingFace->fTalking`), Wartezeiten laufen mit Fristen auf `GetJA2Clock()`; die Dialogwarteschlange wird nie gewaltsam geleert. Nie einen Spruch für einen Söldner ohne Gesicht oder einen, der nicht sprechen kann, in die Warteschlange stellen (er sperrt die Pause für immer).
- Jeder Task schreibt offene Punkte, Abweichungen und Grenzen, die er findet, in die Übertragsliste `../../work/5f-uebertrag.md` (außerhalb des Repos, relativ zum Worktree); Task 4 überträgt sie in die Docs.

## Entscheidungen

1. **Die 2 Sekunden (offener Punkt aus 5a):** Das Original plant die Abschiede mit `DelayedMercQuote(NOBODY, DQ__START_EVERYONE_TALKING_AT_END_OF_GAME, Weltsekunden + 2)`. Hier bleibt der Zeitgeber von 3c auf der Spieluhr (`SetCustomizableTimerCallbackAndDelay`), weil die Weltuhr bei gesperrter Oberfläche steht. Die Konstante heißt jetzt `UB::GOODBYES_DELAY_MS = 2000` (vorher `CREDITS_DELAY_MS`, gleicher Wert). `DQ_START_EVERYONE_TALKING_AT_END_OF_GAME` und `DQ_FADE_OUT_TO_END_GAME_CINEMATIC` werden nie eingeplant und landen beide im Zweig „not used“ von `UB::SayDelayedMercQuote` (statt `LaterEvent(…, "5f")`). Damit ist der Punkt beantwortet: Beide 2-s-Wartezeiten des Endes sind da, auf der Spieluhr.
2. **Abschiedszeilen** (`EndGameEveryoneSayTheirGoodByQuotes`): erst jeder Sprecher mit `IsQualifiedMerc` `QUOTE_RENEWING_CAUSE_BUDDY_2_ON_TEAM`, in Teamreihenfolge; dann jeder Sprecher `QUOTE_END_GAME_COMMENT`, in Teamreihenfolge; danach ein Dialogereignis `DialogueEventCallback<UB::OnGoodbyesDone>` (statt `MULTIPURPOSE_SPECIAL_EVENT_TEAM_MEMBERS_DONE_TALKING`). Gezählt wird das ganze Team, auch Söldner in anderen Sektoren (wie ausgeliefert).
3. **Sprecher** (`UB::GoodbyeSpeakers()`): `bActive`, `bLife >= OKLIFE`, kein Begleiter (`AM_AN_EPC`), kein Fahrzeug (`SOLDIER_VEHICLE`), kein Roboter, Gesicht vorhanden (`s->face`), `bAssignment` nicht `IN_TRANSIT`, `ASSIGNMENT_POW` oder `ASSIGNMENT_DEAD`. **Abweichung (behoben):** Das Original stellt Zeilen für jeden lebenden Söldner ein, auch ohne Gesicht oder unterwegs; eine solche Zeile spielt nie und hält die Warteschlange und damit das Ende für immer an. Was `TacticalCharacterDialogue` selbst ablehnt (vergast, eben derselbe Spruch), fällt still weg; das Ereignis am Ende kommt trotzdem.
4. **Nach den Abschieden** (`HandleEveryoneDoneTheirEndGameQuotes`): Oberfläche frei (`LU_ENDUILOCK`). Ist `UB::IsLaptopBroken()` → Merker „Laptop war am Ende kaputt“ setzen und wie bisher ausblenden zum Abspann (`FadeOutToUBCredits()`, der heutige Weg von `EndUBEndingInFinalSector`). Sonst ausblenden zum Laptop (`FadeOutToUBEndLaptop()`): `InternalLeaveTacticalScreen(LAPTOP_SCREEN)`, danach `UB::AddEndGameMail()`.
5. **Glückwunsch-Mails** (`HandleAddingTheEndGameEmails`), Absender `MAIL_ENRICO`, Zeit `GetWorldTotalMin()`, Offsets in `email25.edt` (Datensätze zu 320 Zeichen, erster = Betreff): `MAIL_CONGRATS{44,4}` (12a: Miguel tot, Manuel nie angeworben), `MAIL_CONGRATS_MIGUEL_SICK{48,5}` (12b: Miguel lebt, Manuel nie angeworben), `MAIL_CONGRATS_MIGUEL_MANUEL_DEAD{53,6}` (12c), `MAIL_CONGRATS_MIGUEL_MANUEL_ALIVE{59,6}` (12d), `MAIL_CONGRATS_MANUEL_DEAD{65,5}` (12e), `MAIL_CONGRATS_MANUEL_ALIVE{70,5}` (12f). `70 + 5 = 75 = MAIL_AIM_DISCOUNT.offset`. Wahl in der Reihenfolge des Originals: `!miguel && !hired` → 12a; `miguel && !hired` → 12b; `miguel && !alive` → 12c; `miguel && alive && hired` → 12d; `!miguel && !alive` → 12e; `!miguel && alive && hired` → 12f. Eingaben: Miguel lebt = Fakt 414 falsch; Manuel lebt = `gMercProfiles[MANUEL].bMercStatus != MERC_IS_DEAD`; angeworben = `PROFILE_MISC_FLAG_RECRUITED`. **Wie ausgeliefert:** Ein nie angeworbener, getöteter Manuel bekommt 12b (ohne Trauer um Manuel); ohne Import sind 12a, 12e, 12f unerreichbar, bleiben aber in der Tabelle.
6. **Laptop am Ende:** Er ist ganz benutzbar (Mails lesen, Seiten ansehen), wie im Original. Jeder Weg hinaus (`LeaveLapTopScreen`) führt, solange `UB::IsEndingUnderway()`, in den Abspann: `SetLaptopExitScreen(CREDIT_SCREEN)`, `SetPendingNewScreen(CREDIT_SCREEN)`, ohne den Übergang zur Karte und **vor** der Sonderbehandlung von `LaptopSaveInfo.gfNewGameLaptop` (sonst schluckt ein neues Spiel ohne Laptopbesuch den ersten Ausgang). In `ExitLaptop` danach `ReStartingGame()` (`HandleJa25EndGameAndGoToCreditsScreen(FALSE)`). Speichern bleibt gesperrt (`CanGameBeSaved`, seit 3c). Lässt sich der Laptop aus der Taktikansicht nicht sauber öffnen (Selbsttest zeigt Fehler in Kartenzuständen), darf der Weg über die Kartenansicht gehen (`MAP_SCREEN` mit sofortigem Wechsel zum Laptop), ohne dass die Karte je gezeichnet wird; das kommt dann in die Übertragsliste.
7. **Abspann ohne Laptop** (`Credits.c`): Mit UB und gesetztem Merker liest der Abspann zuerst `binarydata/nolaptop.edt` (305 Zeilen zu 80 Zeichen, nur in den UB-Daten), am Ende dieser Datei oder bei ESC weiter mit `credits.edt` ab Zeile 0, ohne die laufenden Zeilen zu löschen; ESC im gewöhnlichen Teil beendet den Abspann wie bisher. Der Merker wird beim Öffnen des Abspanns genommen und gelöscht (`UB::TakeNoLaptopCredits()`), der Abspann aus dem Hauptmenü ist also immer der gewöhnliche. `nolaptop.edt` kommt als Eintrag `NOLAPTOP` in die Tabelle von `EDTFile` (`src/externalized/strings/EDT.h`, Kommentar „only Unfinished Business has it“); JA2 öffnet ihn nie.
8. **Zeile 0 der Abspanndateien:** Der Fork erhöht `guiCurrentCreditRecord` vor dem Lesen und überspringt so Zeile 0, die Steuerzeile (Farben, Abstände, Tempo, Abschnitt). Das Original liest ab Zeile 0. In `nolaptop.edt` fehlte sonst `S30` und der Beginn des Abschnitts, nach dem Wechsel in `credits.edt` dessen `S10`. **Mit UB** liest der Abspann jede Datei ab Zeile 0 (wie das Original, auch der gewöhnliche Abspann von UB). **JA2 bleibt unverändert** (liest weiter ab Zeile 1); dass JA2s eigene Zeile 0 nie gelesen wird, ist ein Fehler des Forks, der das Tempo des JA2-Abspanns sichtbar ändern würde, wenn man ihn behebt: nur als offener Punkt für den Nutzer in `naechste-schritte.md`.
9. **Gesichter beim Sprechen:** `Faces.cc` (Stelle `fTalking && IN_ENDGAME_SEQUENCE`) gilt mit UB auch, solange `UB::IsEndingUnderway()` (wie ausgeliefert, wo das Kennzeichen während der Abschiede gesetzt ist). `IN_ENDGAME_SEQUENCE` selbst bleibt mit UB ungesetzt (3c).
10. **Nicht übernommen:** `fPlayerFinishedTheGame` und der Code `Q` (Sprüche im Abspann) bleiben weg (3c Entscheidung 10; weder `credits.edt` noch `nolaptop.edt` von UB enthalten `Q`).
11. **`STATE_VERSION` bleibt 15, Mod bleibt 0.15.0.** Nach Regel 2 ist kein Schritt nötig: keine Einrichtung außerhalb von `ub.*`, keine Änderung am Lesen der Skripte, kein neuer gespeicherter Zustand (der Merker aus Entscheidung 4 ist flüchtig wie `gfPlayersLaptopWasntWorkingAtEndOfGame` des Originals; ab dem Schalter lässt sich nicht speichern). Task 4 prüft das (Speichern in K16 und im Laptop am Ende gesperrt).

## Review Focus

1. **Ein Söldner, der nicht sprechen kann** (ohne Gesicht, unterwegs, gefangen, Fahrzeug, Roboter, Begleiter, `bLife < OKLIFE`): keine Zeile, das Ereignis nach den Abschieden kommt, das Ende hängt nicht. Test in Task 1.
2. **Tasten während der Abschiede** (LEERTASTE/ESC überspringen Sprüche): das Ende geht trotzdem weiter zu Laptop oder Abspann, nie zur Karte. Test in Task 1 (zweiter Durchlauf).
3. **Jeder Ausgang aus dem Laptop am Ende** führt in den Abspann, auch bei `gfNewGameLaptop`, Speichern bleibt gesperrt, danach Hauptmenü und ein neues Spiel ohne Reste. Test in Task 2.
4. **Merker „Laptop kaputt“ nur einmal:** Der Abspann aus dem Hauptmenü danach ist der gewöhnliche; der Wechsel am Dateiende von `nolaptop.edt` läuft ohne ESC. Test in Task 3.
5. **JA2 ohne UB:** Ende der Königin, Laptop (Ausgang zur Karte), Abspann (248 Zeilen, ab Zeile 1) unverändert. Jeder Task prüft mit `-`.

---

### Task 1: Abschiedssprüche in K16

**Files:**
- Create: `src/game/UnfinishedBusiness/UB_EndGame.{h,cc}`, `UB_EndGame_unittest.cc` (CMakeLists ergänzen)
- Modify: `UB_MainQuest.h` (`CREDITS_DELAY_MS` → `GOODBYES_DELAY_MS`, Kommentar), `src/game/Tactical/End_Game.{h,cc}` (`EndUBEndingInFinalSector` ruft `UB::SayGoodbyes()`; der heutige Ausblendweg wird `FadeOutToUBCredits()`), `UB_Dialogue.cc` (Entscheidung 1), `src/game/Tactical/Faces.cc` (Entscheidung 9)
- Test: `src/game/SelfTest_EndGame.cc` (`EndingStep`)

**Interfaces:**
- Produces (`UB_EndGame.h`):
  - `struct GoodbyeSpeaker { UINT8 profile; UINT8 merc_type; };` `struct GoodbyeLine { UINT8 profile; UINT16 quote; bool operator==(GoodbyeLine const&) const = default; };`
  - `std::vector<GoodbyeLine> UB::GoodbyeLines(std::vector<GoodbyeSpeaker> const& team_in_order)` – reine Funktion (Entscheidung 2).
  - `std::vector<SOLDIERTYPE*> UB::GoodbyeSpeakers()` (Entscheidung 3, Teamreihenfolge).
  - `void UB::SayGoodbyes()`; `void UB::OnGoodbyesDone()` (in diesem Task: Oberfläche frei, `FadeOutToUBCredits()`).
  - `End_Game.h`: `void FadeOutToUBCredits(void);`
  - `UB_MainQuest.h`: `constexpr UINT32 GOODBYES_DELAY_MS = 2000;`

- [ ] **Step 1: Failing Unit-Tests** `UBEndGame.*`: `GoodbyeLines({{0, MERC_TYPE__PLAYER_CHARACTER}, {AIM_X, MERC_TYPE__AIM_MERC}, {GASTON, MERC_TYPE__MERC}})` == `{{0, QUOTE_RENEWING_CAUSE_BUDDY_2_ON_TEAM}, {GASTON, QUOTE_RENEWING_CAUSE_BUDDY_2_ON_TEAM}, {0, QUOTE_END_GAME_COMMENT}, {AIM_X, QUOTE_END_GAME_COMMENT}, {GASTON, QUOTE_END_GAME_COMMENT}}` (`AIM_X` ein A.I.M.-Profil der Tests); nur A.I.M. → nur `QUOTE_END_GAME_COMMENT`; leer → leer; `MANUEL`, `BIGGENS`, `TEX`, `STOGIE` zählen als qualifiziert.
- [ ] **Step 2: Failing Selbsttest `ending` erweitert:** Zeilen ab dem Einblenden von K16 über `gOnCharacterDialogue` aufzeichnen, sprechende Gesichter überspringen. Erster Durchlauf: frühestens `GOODBYES_DELAY_MS` nach dem Einblenden die erste Zeile; die Folge ist genau `GoodbyeLines` der Sprecher (der eigene Charakter aus `HireMercs(0, NUM_HIRED)` zuerst mit `…BUDDY_2…`, dann jeder Sprecher in Teamreihenfolge `QUOTE_END_GAME_COMMENT`, auch der Söldner in H7, wenn er ein Gesicht hat – ins Protokoll schreiben, ob er eins hat); nach der letzten Zeile innerhalb einer Frist (`GetJA2Clock`) `OnGoodbyesDone`, dann der Abspann (Laptop ist hier kaputt). Oberfläche bis dahin gesperrt, Karte und Speichern zu (`CheckLockedDuringTheEnd`). Zweiter Durchlauf (aus dem Spielstand): vor dem Schalter einen Söldner in L15-3 auf `bLife = OKLIFE - 1` (bei Bewusstsein) setzen → er sagt nichts; in der ersten Abschiedszeile LEERTASTE und ESC → das Ende geht weiter, nie `MAP_SCREEN`. Mit `-` (JA2): Ende der Königin wie bisher (`JA2EndingStep`), keine UB-Zeile.
- [ ] **Step 3: Lauf bestätigt das Fehlschlagen.**
- [ ] **Step 4: Umsetzen** (Entscheidungen 1-3, 9; `OnGoodbyesDone` geht in diesem Task immer zum Abspann).
- [ ] **Step 5: Unit-Tests, `ending`, `ending-video`, `ending-missing`, `missileswitch`, `controlpanel`, `morris`, `dialogue` mit und ohne UB grün** (`missileswitch` geht durch das Ende: Frames-Budget prüfen).
- [ ] **Step 6: Commit** `Let the mercs of Unfinished Business say goodbye at the end`.

### Task 2: Laptop am Ende mit Enricos Glückwunsch

**Files:**
- Modify: `UB_EMail.h` (sechs Konstanten aus Entscheidung 5), `UB_EndGame.{h,cc}`, `End_Game.{h,cc}` (`FadeOutToUBEndLaptop()`), `src/game/Laptop/Laptop.cc` (`LeaveLapTopScreen`, `ExitLaptop`), `UB_EndGame_unittest.cc`
- Test: `SelfTest_EndGame.cc`

**Interfaces:**
- Consumes: `UB::OnGoodbyesDone`, `FadeOutToUBCredits` (Task 1); `UB::IsLaptopBroken` (5b); `UB::IsEndingUnderway` (3c).
- Produces: `UB::MailText UB::EndGameMail(bool miguel_alive, bool manuel_alive, bool manuel_hired)` – reine Funktion; `void UB::AddEndGameMail()`; `End_Game.h`: `void FadeOutToUBEndLaptop(void);` `OnGoodbyesDone` verzweigt nach Entscheidung 4.

- [ ] **Step 1: Failing Unit-Tests:** `EndGameMail(false, true, false)` und `(false, false, false)` → `MAIL_CONGRATS` (44); `(true, true, false)` und `(true, false, false)` → `MAIL_CONGRATS_MIGUEL_SICK` (48); `(true, false, true)` → 53; `(true, true, true)` → 59; `(false, false, true)` → 65; `(false, true, true)` → 70; Längen 4, 5, 6, 6, 5, 5; `MAIL_CONGRATS_MANUEL_ALIVE.offset + .length == MAIL_AIM_DISCOUNT.offset`.
- [ ] **Step 2: Failing Selbsttest `ending`, zweiter Durchlauf:** nach dem Laden vor dem Schalter `gubQuest[QUEST_FIX_LAPTOP] = QUESTDONE` und Manuel angeworben und lebend (`PROFILE_MISC_FLAG_RECRUITED`). Nach den Abschieden `LAPTOP_SCREEN` (kein Abspann davor, nie `MAP_SCREEN`); die neueste Mail hat Offset 59, Absender `MAIL_ENRICO`, ist ungelesen, ihr Betreff ist Datensatz 59 von `email25.edt`; genau eine Glückwunsch-Mail. `CanGameBeSaved()` falsch. Danach im Laptop `AddEndGameMail()` mit Manuel nicht angeworben → neueste Mail 48; angeworben und `MERC_IS_DEAD` → 53. `LaptopSaveInfo.gfNewGameLaptop = TRUE` setzen, ESC → `CREDIT_SCREEN` (gewöhnlicher Abspann, `credits.edt`), ESC → Hauptmenü. `CheckLockedDuringTheEnd` lässt den Laptop nur in dieser Phase zu. Mit `-` (JA2): `hiring` und `economy` (Laptop verlassen führt zur Karte) unverändert.
- [ ] **Step 3: Lauf bestätigt das Fehlschlagen.**
- [ ] **Step 4: Umsetzen** (Entscheidungen 4-6).
- [ ] **Step 5: Unit-Tests, `ending`, `ending-video`, `ending-missing`, `missileswitch`, `laptopquest`, `emails`, `hiring`, `economy` mit und ohne UB grün.**
- [ ] **Step 6: Commit** `Show Enrico's congratulations in the laptop at the end of Unfinished Business`.

### Task 3: Abspann ohne Laptop (NOLAPTOP.EDT)

**Files:**
- Modify: `src/externalized/strings/EDT.h` (Eintrag und `NOLAPTOP`, Entscheidung 7), `src/game/Credits.{h,cc}`, `UB_EndGame.{h,cc}` (Merker), `UB_EndGame_unittest.cc`
- Test: `SelfTest_EndGame.cc`

**Interfaces:**
- Consumes: `UB::OnGoodbyesDone` (Task 1, 2).
- Produces: `void UB::NoteLaptopBrokenAtEnd()`, `bool UB::TakeNoLaptopCredits()` (gibt den Merker zurück und löscht ihn); `Credits.h`: `struct CreditsReading { bool no_laptop; UINT32 record; };` `CreditsReading GetCreditsReading();` (Teil und zuletzt gelesene Zeile), `void SetNextCreditRecord(UINT32 record);` (nur für den Selbsttest, nächste zu lesende Zeile des laufenden Teils).

- [ ] **Step 1: Failing Unit-Test:** `NoteLaptopBrokenAtEnd()`, dann `TakeNoLaptopCredits()` wahr, ein zweites Mal falsch; ohne Notiz falsch.
- [ ] **Step 2: Failing Selbsttest `ending`, erster Durchlauf** (Laptop kaputt): nach den Abschieden `CREDIT_SCREEN`, nie `LAPTOP_SCREEN`; `GetCreditsReading()` nach dem ersten Lesen `{true, 0}`; `nolaptop.edt` hat 305 Zeilen. Wechsel nach `EndingVideoData`: bei `Broken` (`ending`) `SetNextCreditRecord(304)` → nach Zeile 304 ohne Taste `no_laptop` falsch und nächste Zeile 0 von `credits.edt`; bei `TestClip`/`Missing` (`ending-video`, `ending-missing`) ESC → noch `CREDIT_SCREEN`, `no_laptop` falsch, nächste Zeile 0 von `credits.edt`. Danach ESC → Hauptmenü. Zweiter Durchlauf (Laptop repariert, Task 2): nach dem Laptop `no_laptop` von Anfang an falsch, erste Zeile 0. Am Schluss aus dem Hauptmenü `SetPendingNewScreen(CREDIT_SCREEN)`: `no_laptop` falsch, ESC → Hauptmenü. Mit `-` (JA2): `CreditsRows() == 248`, `no_laptop` falsch, erste gelesene Zeile 1 (wie bisher), ESC beendet sofort.
- [ ] **Step 3: Lauf bestätigt das Fehlschlagen.**
- [ ] **Step 4: Umsetzen** (Entscheidungen 4, 7, 8).
- [ ] **Step 5: Unit-Tests, `ending`, `ending-video`, `ending-missing`, `missileswitch` mit und ohne UB grün.**
- [ ] **Step 6: Commit** `Begin the credits with NOLAPTOP.EDT when the laptop of Unfinished Business stayed broken`.

### Task 4: Spielstände, Dokumentation, Abnahme

**Files:**
- Modify: `UnfinishedBusiness_unittest.cc` (nur falls ein Test die Version prüft: bleibt 15), `docs/unfinished-business/progress.md`, `README.md`, `naechste-schritte.md`

**Interfaces:**
- Consumes: alles aus Task 1-3.

- [ ] **Step 1: Prüfen statt Version erhöhen** (Entscheidung 11): `git diff` seit dem Plan zeigt keinen neuen `ub.*`-Schlüssel, nichts Neues außerhalb von `ub.*` beim neuen Spiel oder an einem einmaligen Auslöser, keine Änderung an `NPC.cc`/Skripten. `ending` prüft, dass in K16 und im Laptop am Ende nicht gespeichert werden kann. `migration` unverändert grün (Versionen 11-15 lesbar). Fände sich doch Zustand, der einen Schritt braucht: `STATE_VERSION` 16, `MigrateTo16` nach `MigrateTo15`, Mod 0.16.0, Satz in `UB_GameStart.h`, und das in die Übertragsliste.
- [ ] **Step 2: Dokumentation:** `progress.md` neuer Abschnitt „Etappe 5f“ über 5e (Ablauf vom Schalter bis zum Abspann; Entscheidungen; behoben: Zeilen nur für Sprecher, die sprechen können (Entscheidung 3), Zeile 0 der Abspanndateien mit UB (Entscheidung 8); wie ausgeliefert: ganzes Team spricht, getöteter nie angeworbener Manuel → 12b, 12a/12e/12f ohne Import unerreichbar, Laptop am Ende ganz benutzbar, ESC im NOLAPTOP-Teil wechselt nur; Abweichung: 2 s auf der Spieluhr; keine neuen Schlüssel, `STATE_VERSION` bleibt 15; Punkte der Übertragsliste). In „Etappe 3c“ die Grenze „Kein Laptop und keine Abschiedszitate“ mit „seit 5f“ ergänzen; „Stage 5“-Kommentar in `End_Game.cc` ist mit Task 1 weg. Patch-Tabelle: PATCH134 ca2beb4f und e413c286 erledigt; PATCH140 05b0fc15 erledigt (Start von Quest 23 seit 3a über `UB::StartMainQuest`, das Ende bis zum Laptop jetzt). `README.md`: Zeile `ending` (und `ending-video`, `ending-missing`, `missileswitch`) neu beschreiben; Sichtprüfung: Ton und Untertitel der Abschiede, Gesichter beim Sprechen, Laptop mit Enricos Mail, NOLAPTOP-Text, Tempo und Wechsel, ESC. `naechste-schritte.md`: 5f fertig, weiter mit 5g, „Offene Punkte aus 5f“ (darunter Zeile 0 des JA2-Abspanns aus Entscheidung 8 als Frage an den Nutzer); 5a-Punkt „2 Sekunden des Endes“ beantwortet; 3-Punkt „Laptop, Abschiedszitate …“ erledigt; „Glückwünsche des Endes (sechs Fassungen, 5f)“ erledigt.
- [ ] **Step 3: Gesamtabnahme:** voller Build ohne neue Warnungen und mit `-Werror=narrowing`, `cargo test --workspace`, alle Unit-Tests, alle Selbsttests mit und ohne UB (README-Liste), ein JA2-Spielstand lädt.
- [ ] **Step 4: Commit** `Document the end of Unfinished Business`.
