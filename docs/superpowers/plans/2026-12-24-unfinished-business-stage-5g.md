# Unfinished Business, Etappe 5g (Reste der Priorität 2 und Aufräumen) – Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Die letzten Spielregeln von UB gelten: geringerer Moralabzug für getötete Zivilisten, Moral der KI, schnellere Abnutzung der Tarnung, Steine werfende Zivilisten, Zivilisten und ihre Zitate wie in UB, kein JA2-Ereignis trifft eine UB-Figur in einem JA2-Profilplatz, der Ventilator ist zu hören, zurückeroberte Sektoren verlieren ihre Detail-Platzierungen, I13-1/J13-1 nehmen fehlende Bilder aus Tileset 0. Dazu laufen die Selbsttests stabil. Danach steht jede Zeile der Patch-Tabelle in `progress.md` auf „erledigt“ oder „weggelassen“ mit Grund, und 5h (Durchspielen) kann beginnen.

**Architecture:** Ein neues UB-Modul `UB_Rules` mit reinen Funktionen für die Zahlen und Tabellen (Moral, Tarnung, Steine, Zivilisten, Zitate, Ventilator-Ton), Unit-Tests dafür, und Aufrufe hinter `UB::IsActive()` in den JA2-Dateien. Der Ventilator-Ton braucht in `Sound_Control` Positionsgeräusche aus einer Datei (JA2 nutzt sie nicht, verhält sich gleich). Kein neuer Spielstandzustand: Ton, Platzierungen und Regeln ergeben sich bei jedem Laden neu, `STATE_VERSION` bleibt 15.

**Tech Stack:** C++20, GoogleTest, Selbsttests

**Spec:** `docs/superpowers/specs/2026-12-13-unfinished-business-design.md` (Etappe 5); Überblick und Nutzerentscheidungen im Plan von 5a, Spielstandregeln in `docs/unfinished-business/progress.md` (5a, Regeln 1-5), Patch-Tabelle in `progress.md` („Patches“), offene Punkte in `naechste-schritte.md` (5a-5f, „Offene Punkte aus 4a und 4b“, „Offene Punkte aus Etappe 3“, „Gesammelte Punkte“, „Zurückgestellt“).

**Vorlage (ausgelieferte Fassung, `ORIG` = Quelltext von UB, Vergleich = `ja2-ub-comparison`):** `Tactical/Morale.c` (44), `TacticalAI/AIUtils.c` (`CalcMorale`), `TacticalAI/DecideAction.c` (1957-1990), `Strategic/Strategic Merc Handler.c` (996, 1080-1090), `TacticalAI/Attacks.c` (490-500, 687-695, 855-875, 1609-1625, 1866-1900), `Tactical/Soldier Create.c` (Zivilisten), `Tactical/Civ Quotes.c` (25-80, 433-505, 795-815), `Tactical/Ja25_Tactical.c` (395-500, 602-635), `Strategic/strategicmap.c` (5390-5500, 5833-5880), `Strategic/Ja25 Strategic Ai.c` (2609-2642), `Strategic/Queen Command.c` (362-376), `TileEngine/worlddef.c` (378-480), `Strategic/PreBattle Interface.c` (2023-2043), `Strategic/Merc Contract.c` (1195-1235). Vergleichscommits: PATCH016 91cf4f8c, PATCH019 9a40d982, PATCH107 672d4983 und de653828, PATCH108 d2f4cc93, PATCH139 d5c98164, PATCH144 b22a1440, PATCH150 1e5d775f, PATCH154 95c5a35e, PATCH160 278936cc, PATCH163 42c9279a, PATCH006 45ecca24, PATCH043 0fd9e964, PATCH060 06150414, PATCH061 805fd3a2.

## Global Constraints

- Ohne aktive UB-Mod bleibt JA2 unverändert.
- UB nur über `UB::IsActive()`/`UB::IsEnabledIn()`.
- Spielstände ab Version 11 bleiben lesbar (Migration, nie Ablehnung älterer ≥11); neue ub.*-Schlüssel mit Standardwerten.
- Zahlen 1:1 aus UB; offensichtliche Fehler des Originals beheben und in progress.md dokumentieren.
- Keine Originaltexte im Repo (Strings aus den UB-Daten laden), keine persönlichen Pfade in Docs.
- Tabs.
- Commits als yoshi5534 <yoshi5534@users.noreply.github.com> mit Trailer "Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>".
- Vor iOS-relevantem Code: -Werror=narrowing.
- Wie 5a-5f: Branch `feature/unfinished-business`, kein Upstream-PR, `ios-port` nicht mergen, Push nach Abschluss. Kein Import (Nutzerentscheidung 2026-12-20).
- Ein Fehler, der auch reines JA2 trifft, kommt in einen eigenen Commit (er wird nach `ios-port` übernommen) und in progress.md unter „Fehler von JA2, hier behoben“.
- Selbsttests: `tools/selftest.sh <build> <ja2-dir> <ub-data|-> <test>`. Sprüche werden übersprungen (`InternalShutupaYoFace(gpCurrentTalkingFace, TRUE)`, wenn `gpCurrentTalkingFace->fTalking`), Wartezeiten laufen mit Fristen auf `GetJA2Clock()`, nicht mit Bildzählern; die Dialogwarteschlange wird nie gewaltsam geleert. Nie einen Spruch für einen Söldner ohne Gesicht oder einen, der nicht sprechen kann, in die Warteschlange stellen.
- Jeder Task schreibt offene Punkte, Abweichungen und Grenzen in die Übertragsliste `../../work/5g-uebertrag.md` (außerhalb des Repos, relativ zum Worktree); Task 6 überträgt sie in die Docs.

## Entscheidungen

1. **Moral (PATCH016):** Mit UB kostet ein getöteter Zivilist −1 statt −5 (`STRATEGIC_MORALE_EVENT`, `Morale.c:44`). Die Zeile in progress.md („Abzug ist −5 statt −1“) meint den Fork heute; UB ist −1.
2. **Tarnung (PATCH163): 3 pro Stunde, nicht 2.** Das Original (`Strategic Merc Handler.c:1082`, `bCamo -= 3`) und der Vergleichscommit 42c9279a (JA2 `-= 2` → UB `-= 3`) sind eindeutig; die Zeile in progress.md und die Forschungsnotiz („2 statt 3“) beschreiben den Fork, nicht UB. Mit UB: `bCamo <= 3` → 0 mit Meldung, sonst `-= 3`. Söldner mit `CAMOUFLAGED` (Tex) wie bisher ausgenommen.
3. **Moral der KI (PATCH139):** Mit UB in `CalcMorale` nach den Befehlen: nicht unter Feuer +1, `bShock > 0` −1, dann Atem wie JA2, Leben: `> 75` +1, sonst `< 40` −1 und `< 28` noch −1 und höchstens `MORALE_WORRIED`; das JA2-„nicht unter Feuer +1“ am Ende entfällt; danach die Begrenzung wie JA2. In `DecideActionRed`: `MORALE_HOPELESS` Verstecken +2 (statt +1), `MORALE_WORRIED` Suchen −2 und Verstecken +2 (statt −1/+1). Der auskommentierte Block „injured/under fire“ des Originals bleibt weg.
4. **Steine (PATCH160):** Mit UB: Sicherheitsabstand 0 für `ROCK`/`ROCK2`; die Sparregel für Würfe gilt nicht für Steine; Schaden eines Steins nur auf dem Zielfeld (Abstand > 0 → 0). **Behoben:** Das Original prüft dort nur `ROCK`, an den beiden anderen Stellen `ROCK` und `ROCK2`; hier beide. `EstimateThrowDamage` für `CIV_TEAM` mit Stein: Abstand `< 5` → 10, sonst 100. `CheckIfTossPossible`: ein Zivilist ohne Werfer und Granate nimmt den ersten Gegenstand der Klasse `IC_THROWN`.
5. **Zivilisten (PATCH144):** Mit UB würfelt ein Zivilist mit zufälligem Körper `roll < 20` FATCIV, `< 60` MANCIV, `< 80` MINICIV, sonst DRESSCIV, keine Kinder. Die Umbenennung der Zivilgruppen 15-18 ist nur ein Name im Quelltext ohne Verhalten (weggelassen); das Ereignis „Meinung der Städte“ gibt es im Fork nicht mehr.
6. **Zitate der Zivilisten (PATCH150):** Mit UB: Ein Zivilist, der kein feindlicher Soldat ist, sagt `bNeutral` → 43 (nicht feindlich); sonst Körper REGMALE/REGFEMALE/BIGMALE → 40 (kann kämpfen), `bLife < bLifeMax` → 42 (verletzt), sonst 41 (feindlich). Feindliche Soldaten wie JA2 (Drohung, verletzt, Elite, Verwaltung). Keine Hinweise, keine Sektor-Dateien, kein Kauern, keine Bettler. Die Zitate 40-43 haben je 14 Einträge (`civ40.edt` bis `civ43.edt` liegen in den UB-Daten). JA2 behält seine Tabelle.
7. **JA2-Figuren in UB-Plätzen (PATCH107, PATCH019):** Jede JA2-Stelle, die nach einem Profil der Plätze 57-65 oder 73-77 fragt (dort stehen PGMALE4, Gaston, Stogie, Manuel, Biggens, John Kulba, Roboter, Tex, Slay von UB, Betty, Raul, Morris, Jerry, Rudy), wird geprüft: schon hinter `campaign_arulco_events` oder `UB::IsActive()` → gut; sonst hinter `!UB::IsActive()` stellen, wenn das Original sie abschaltet. Sicher zu ändern: `MakeCivHostile` (`IRA`, `DIMITRI`, `MIGUEL`, `CARLOS` mit UB wie jeder andere Zivilist; Manuel wird nicht zum Rebellen gegen beide Seiten). `UpdateBuddyAndHatedCounters` bleibt: Der Fork schließt mit UB 61 und 64 aus, im Original ist `SLAY` Platz 65 (Slay nur mit Import), gleiches Verhalten. Die Eiswagen-Stelle in `AddPlacementToWorld` wirkt mit UB nie (kein Eiswagen im Team), bleibt. PATCH019 (Slay-Ereignisse) ist seit 4a erledigt (`HandleSlayDailyEvent` mit UB aus, `HourlyCheckIfSlayAloneSoHeCanLeave` hinter `campaign_arulco_events`, Test `characters`).
8. **Abgang (PATCH154):** Mit UB kommt beim Abgang eines Söldners kein Fenster (wie ausgeliefert, `Merc Contract.c:1195-1230`): Die Ausrüstung bleibt im Sektor, `MercDepartEquipmentBoxCallBack(MSG_BOX_RETURN_OK)`, dann `UnLockPauseState()`/`UnPauseGame()` wie im Zweig `IsDismissedBeforeArrival`. Die Fragen nach Omerta/Drassen kommen ohnehin nie (`equipment_shipment` aus). Die Rückfallmeldung für Söldner ohne Profil bleibt (UB würde dort Profil 200 lesen; jeder UB-Söldner hat ein Profil).
9. **Ventilator-Ton (PATCH006 Rest):** `sounds/powergenfan.wav` als ortsfestes Positionsgeräusch: in J13 auf 10979, wenn der Ventilator läuft; in J14-1 auf 19749, wenn er läuft. **Behoben:** Das Original spielt ihn in J14-1 auch bei angehaltenem Ventilator (`HandleFirstPartOfTunnelFanSound`), obwohl es ihn in J13 beim Anhalten abstellt; hier nur bei laufendem. Anhalten und Sprengen nehmen den Ton weg, Wiederanlaufen bringt ihn, Verlassen und Laden räumen ihn ab und setzen ihn nach dem Laden der Karte neu (der Ton steht nicht im Spielstand, wie im Original, das ihn beim Laden löscht). **Nachtrag (Review von Task 3, afd96538f): wie im Original.** Der Ton spielt in J14-1 auch bei angehaltenem Ventilator, denn der läuft wieder an, sobald niemand in J13 ist; das ist kein Fehler des Originals. Ortsfeste Positionsgeräusche haben wie im Original mindestens Lautstärke 5.
10. **Detail-Platzierungen (PATCH127 Rest):** Mit UB nimmt `PrepareEnemyForSectorBattle` ganz am Anfang (auch im Untergrund) jedem Platz des Feindteams die Detail-Platzierung, wenn `UB::WasSectorLiberated(gWorldSector)`. Nur die geladene Liste, nichts Gespeichertes.
11. **Tileset (offener Punkt 4a/4b):** Wie das Original (`worlddef.c:454-475`): Mit UB-Tilesets nimmt eine Karte mit JA2-Tileset (`< DEFAULT_JA25_TILESET`) für fehlende Bilder Tileset 0 (`GENERIC_1`), außer `SPECIALTILES`; alle anderen Karten weiter 50. Betrifft I13-1 und J13-1. Die Erkennung bleibt die vorhandene (`gubNumTilesets == JA25_NUM_TILESETS`).
12. **Autoresolve (PATCH108):** Der Vorteil von 21 ist weg (442078037), `IsAutoResolveForbidden` gibt es. Es fehlt der Fall „die angreifende Gruppe ist die des Spielers“ (`gpBattleGroup->fPlayer`): kommt dazu. Sonst hat d2f4cc93 nichts, PATCH108 ist danach erledigt.
13. **Weggelassen (mit Grund in der Tabelle):** PATCH025 (Zeichenreihenfolge des Ventilators; Grafikwechsel ist da), PATCH041, PATCH042, PATCH044 (`SOLDIER_Z`), PATCH043 (`IsGridNoInRadiusOfSweetSpot`, nur dafür benutzt): nur Darstellung, braucht einen eigenen Z-Puffer-Weg im Zeichnen, den JA2 und `ios-port` teilen; das Original nennt es selbst einen Behelf. In 5h ansehen; stört es, eigene Etappe. PATCH060 (VAL „leise“): das Wort steht nur im Programm von UB, der Fork bräuchte einen neuen Text in allen Sprachen; die Waffe ist leise (Ton und Schalldämpfer seit 4b). PATCH118 ×2: Alle 24 Karten (Format 26) laden; Format 27 und das eingebettete Radarbild hat keine ausgelieferte Karte, eigene Karten sind nicht Teil von UB.
14. **Nur geprüft, dann erledigt:** PATCH061 (alle umbenannten Dateien werden gelesen, Liste in Task 5), PATCH096 (UB hat nur die Quests 23-26, alle da), PATCH128 (Quest-Mails, Beförderungen seit 5c), PATCH147 (Gaben seit 5c, Spruch der Sperre seit 5e), PATCH169 (jeder `DQ_*`-Fall hat seinen Ort, Liste in Task 5), PATCH107 672d4983 (Entscheidung 7).
15. **Offene Punkte, die bleiben** (mit Grund in `naechste-schritte.md`): Kreaturen im Editor mit UB-Waffen (Editor und eigene Karten gehören nicht zu UB, Kreaturen gibt es in UB nicht); Faustschläge mit `IC_NONE` (der Fork braucht es, weil `NOTHING` bei ihm `IC_NONE` ist; eine Änderung träfe JA2); Spruch ohne Gesicht im JA2-Motor (UB ruft es nicht mehr auf, JA2 nie gesehen). **Frage an den Nutzer bleibt:** Zeile 0 des JA2-Abspanns (5f).
16. **`STATE_VERSION` bleibt 15, Mod bleibt 0.15.0** (Regel 2: kein neuer Schlüssel, nichts Neues außerhalb von `ub.*`). Braucht ein Task doch Zustand: 16 mit `MigrateTo16`, Mod 0.16.0, Satz in `UB_GameStart.h`, Eintrag in der Übertragsliste.

## Review Focus

1. **JA2 ohne UB bleibt gleich** bei jeder neuen Regel (Moral −5, Tarnung 2, Kinder möglich, JA2-Zitate, kein Steinwurf wie heute, Positionsgeräusche der Königin). Jeder Task prüft mit `-` die Werte, die vor der Änderung galten.
2. **Ventilator-Ton nach Laden und Sektorwechsel:** genau ein Geräusch, nie zwei (Laden in J13 bei laufendem Ventilator, dann J14-1, zurück), keins nach dem Sprengen oder bei angehaltenem Ventilator in J14-1. Test in Task 3.
3. **UB-Figuren in JA2-Plätzen:** Kein JA2-Ereignis (Tagesereignisse, Feindseligkeit, Schlüssel, Geld, Sektorbeschreibung) trifft Manuel, Gaston, Stogie, Biggens, Tex, Betty, Raul, Morris, Jerry, Rudy. Test in Task 2 (Manuel feindlich).
4. **Zivilist ohne Wurfgegenstand oder Waffe** und ein verletzter Zivilist: kein Absturz, ein Zitat aus 40-43, kein Hinweis. Test in Task 1 und 2.
5. **Seltene Fehlschläge:** `hiring` und `firstbattle` mit UB je 20-mal hintereinander grün. Task 4.

---

### Task 1: Moral, Tarnung, Moral der KI, Steine

**Files:**
- Create: `src/game/UnfinishedBusiness/UB_Rules.{h,cc}`, `UB_Rules_unittest.cc` (CMakeLists ergänzen)
- Modify: `src/game/Tactical/Morale.cc`, `src/game/Strategic/Strategic_Merc_Handler.cc` (`HourlyCamouflageUpdate`), `src/game/TacticalAI/AIUtils.cc` (`CalcMorale`), `src/game/TacticalAI/DecideAction.cc` (Rot-Tabelle), `src/game/TacticalAI/Attacks.cc` (`CalcBestThrow`, `EstimateThrowDamage`, `CheckIfTossPossible`)
- Test: neuer Selbsttest `p2rules` (`src/game/SelfTest_Rules.{h,cc}`, Eintrag in `SelfTest.cc`, CMakeLists)

**Interfaces:**
- Produces (`UB_Rules.h`, Namensraum `UB`):
  - `INT8 MoraleChange(UINT8 morale_event, INT8 ja2_change);` – −1 für `MORALE_KILLED_CIVILIAN`, sonst `ja2_change`.
  - `constexpr INT8 CAMO_DECAY_PER_HOUR = 3;`
  - `struct MoraleCondition { bool under_fire; bool shocked; INT8 breath; INT8 life; };` `INT8 AdjustAIMorale(INT8 category, MoraleCondition const&);` – der Teil von `CalcMorale` aus Entscheidung 3 ab „nicht unter Feuer“ bis vor die Begrenzung (ungeklammert).
  - `struct MoveTendency { INT8 seek, help, hide, watch; };` `void ApplyRedMoraleTendency(INT8 morale, MoveTendency&);` – alle fünf Stufen, UB-Werte für HOPELESS/WORRIED.
  - `bool IsRock(UINT16 item);` `INT32 CivRockThrowDamage(UINT16 distance);`

- [x] **Step 1: Failing Unit-Tests `UBRules.*`:** `MoraleChange(MORALE_KILLED_CIVILIAN, -5) == -1`, `MoraleChange(MORALE_BATTLE_WON, 4) == 4`; `CAMO_DECAY_PER_HOUR == 3`; `AdjustAIMorale(MORALE_NORMAL, {false, false, 50, 50}) == MORALE_CONFIDENT` (nicht unter Feuer +1), `{true, true, 50, 50}` → `MORALE_WORRIED`, `{true, false, 80, 80}` → `MORALE_FEARLESS` (`NORMAL`+2), `{false, false, 80, 27}` aus `MORALE_FEARLESS` → `MORALE_WORRIED` (Deckel), `{true, false, 5, 27}` aus `MORALE_NORMAL` → `NORMAL−2−2` (Atem `< 40` und `< 10`, Leben `< 40` und `< 28`); `ApplyRedMoraleTendency(MORALE_HOPELESS, {0,0,0,0})` → `{-99,-99,2,-99}`, `MORALE_WORRIED` aus `{1,1,1,1}` → `{-1,1,3,2}`, `MORALE_NORMAL` unverändert; `IsRock(ROCK) && IsRock(ROCK2) && !IsRock(STUN_GRENADE)`; `CivRockThrowDamage(4) == 10`, `CivRockThrowDamage(5) == 100`.
- [x] **Step 2: Failing Selbsttest `p2rules`** (nach `Land()` in H7, mit und ohne UB): (a) Moral: Morale-Felder eines Söldners sichern, `UpdateSoldierMorale(s, STRATEGIC_MORALE_EVENT, erwartet)` anwenden und Ergebnis merken, zurücksetzen, `HandleMoraleEvent(s, MORALE_KILLED_CIVILIAN, s->sSector)` → gleiches Ergebnis; erwartet UB −1, `-` −5 (`UpdateSoldierMorale` für den Test in `Morale.h` freigeben, falls nötig). (b) Tarnung: `bCamo = 10`, `HourlyCamouflageUpdate()` → UB 7 / JA2 8; `bCamo = 3` → UB 0 mit Meldung `STR_CAMO_WORN_OFF` / JA2 1. (c) Steine: einen feindlichen, nicht neutralen Zivilisten (`CIV_TEAM`) mit `ROCK` in `HANDPOS` 6 Felder vor einen Söldner setzen; `CheckIfTossPossible` → UB `bWeaponIn == HANDPOS`; `EstimateThrowDamage(civ, HANDPOS, merc, merc->sGridNo)` → UB 100, auf 3 Felder → 10. Mit `-`: die Ergebnisse von vor der Änderung (vor Step 4 einmal laufen lassen und ins Protokoll schreiben, dann als Erwartung eintragen). Zivilisten ohne Gegenstand: `CheckIfTossPossible` → `NO_SLOT`, kein Absturz.
- [x] **Step 3: Lauf bestätigt das Fehlschlagen.**
- [x] **Step 4: Umsetzen** (Entscheidungen 1-4; jede Stelle `if (UB::IsActive())` um die UB-Funktion, der JA2-Weg bleibt Zeile für Zeile).
- [x] **Step 5: Unit-Tests, `p2rules`, `shooting`, `characters`, `tex`, `sectors` mit und ohne UB grün.**
- [x] **Step 6: Commit** `Apply the morale, camouflage and rock rules of Unfinished Business`.

### Task 2: Zivilisten, ihre Zitate, JA2-Figuren in UB-Plätzen, Abgang

**Files:**
- Modify: `UB_Rules.{h,cc}`, `UB_Rules_unittest.cc`, `src/game/Tactical/Soldier_Create.cc` (Zufallskörper), `src/game/Tactical/Civ_Quotes.{h,cc}` (`DetermineCivQuoteEntry`, `gubNumEntries`, `StartCivQuote`), `src/game/Tactical/Overhead.cc` (`MakeCivHostile`), die übrigen Stellen aus Step 1, `src/game/Strategic/Merc_Contract.cc` (`NotifyPlayerOfMercDepartureAndPromptEquipmentPlacement`)
- Test: `SelfTest_Rules.cc` (`p2rules`), `SelfTest.cc` (`mercleaves`)

**Interfaces:**
- Produces (`UB_Rules.h`): `SoldierBodyType RandomCivBodyType(UINT32 roll);` (roll aus `Random(100)`); `constexpr UINT8 CIV_QUOTE_ENEMY_CAN_FIGHT = 40, CIV_QUOTE_ENEMY_GENERIC = 41, CIV_QUOTE_HURT = 42, CIV_QUOTE_NOT_ENEMY = 43;` `UINT8 CivQuoteForCivilian(bool neutral, SoldierBodyType body, bool hurt);` `UINT8 CivQuoteEntries(UINT8 quote, UINT8 ja2_entries);` (14 für 40-43). In `Civ_Quotes.h` die Namen `CIV_QUOTE_40..43` behalten (JA2), UB benutzt die eigenen Konstanten.

- [x] **Step 1: Bestandsaufnahme PATCH107** (de653828, jede Stelle), Ergebnis als Tabelle in die Übertragsliste: Stelle im Fork, JA2-Profil, wer den Platz in UB hat, heutige Absicherung (`campaign_arulco_events`, `UB::IsActive()`, keine), Folge. Dazu jede weitere Stelle mit einem Namen aus den Plätzen 57-65 und 73-77 (`grep` nach den Namen aus `Soldier_Profile_Type.h`). Ungesicherte Stellen, die das Original abschaltet, kommen in Step 4; Stellen, die mit UB nie erreicht werden, bleiben mit einem Satz in der Tabelle.
- [x] **Step 2: Failing Unit-Tests:** `RandomCivBodyType(0) == FATCIV`, `(19) == FATCIV`, `(20) == MANCIV`, `(59) == MANCIV`, `(60) == MINICIV`, `(79) == MINICIV`, `(80) == DRESSCIV`, `(99) == DRESSCIV`; `CivQuoteForCivilian(true, REGMALE, true) == 43`, `(false, REGMALE, false) == 40`, `(false, BIGMALE, true) == 40`, `(false, MANCIV, true) == 42`, `(false, FATCIV, false) == 41`; `CivQuoteEntries(40, 3) == 14`, `(43, 3) == 14`, `(39, 3) == 3`.
- [x] **Step 3: Failing Selbsttest `p2rules` erweitert:** 200-mal `CreateDetailedPlacementGivenBasicPlacementInfo` für einen Zivilisten mit `BODY_RANDOM` → mit UB nie `HATKIDCIV`/`KIDCIV`, nur die vier Körper; mit `-` mindestens ein Kind. Ein neutraler Zivilist in I10: `StartCivQuote` → Zitat 43, Eintrag `< 12` (`Random(14 - 2)`), Datei `civ43.edt`; nicht neutral, MANCIV, verletzt → 42; ein feindlicher Soldat wie JA2. Mit `-`: JA2-Zitate wie heute (Werte vor der Änderung ins Protokoll, dann als Erwartung). Manuel (`MANUEL`, Platz von `DIMITRI`) über `MakeCivHostile` feindlich machen → mit UB nur gegen den Spieler (`bSide` wie ein gewöhnlicher Zivilist), mit `-` Dimitri wie heute gegen beide. `mercleaves` erweitert: mit UB kein Fenster (`gfInMsgBox`/`DoMessageBox` nicht aufgerufen), Ausrüstung im Sektor, Söldner weg, Pause frei; mit `-` wie bisher mit Fenster.
- [x] **Step 4: Fehlschlagen bestätigen, dann umsetzen** (Entscheidungen 5-8; jede Änderung aus Step 1 hinter `!UB::IsActive()` mit einem Kommentar „Profil N ist in Unfinished Business X“).
- [x] **Step 5: Unit-Tests, `p2rules`, `mercleaves`, `characters`, `recruit`, `tex`, `dialogue`, `dealers`, `quotes` mit und ohne UB grün.**
- [x] **Step 6: Commit** `Let the civilians of Unfinished Business look and talk as there` (und, falls Step 1 Stellen ändert, getrennt `Keep the events of Arulco's characters away from those of Unfinished Business`).

### Task 3: Ventilator-Ton, Detail-Platzierungen, Tileset, Autoresolve

**Files:**
- Modify: `src/game/Utils/Sound_Control.{h,cc}` (Positionsgeräusch aus Datei), `UB_Rules.{h,cc}`, `UB_MainQuest.{h,cc}` (Ton bei Laden, Anhalten, Anlaufen, Sprengen, Verlassen), `src/game/Strategic/Queen_Command.cc` (`PrepareEnemyForSectorBattle`), `src/game/Tactical/Soldier_Init_List.{h,cc}` (Platzierungen abnehmen), `UB_World.{h,cc}`, `src/game/TileEngine/WorldDef.cc` (`GetAdjustedTilesetResource`), `UB_StrategicAI.{h,cc}`, `src/game/Strategic/PreBattle_Interface.cc`, Unit-Tests dazu
- Test: `SelfTest_PowerPlant.cc` (`fan`, `fanblast`), neuer Selbsttest `detailplacements` (in `SelfTest_Rules.cc`), `SelfTest_Items.cc` (`items`), `autoresolve-retreat`

**Interfaces:**
- Produces:
  - `Sound_Control.h`: `INT32 NewPositionSndFromFile(INT16 sGridNo, char const* file);` – ortsfest wie `POSITION_SOUND_STATIONARY_OBJECT`, spielt über `PlayJA2SampleFromFile` (damit `gOnSampleFromFile` es sieht); `POSITIONSND` bekommt `char const* file` (`nullptr` für JA2-Töne).
  - `UB_Rules.h`: `std::optional<GridNo> FanSoundGridNo(SGPSector const& loaded, FanState fan);` (J13 + Running → 10979, J14-1 + Running → 19749, sonst keins). `UB_MainQuest.h`: `constexpr char FAN_SOUND[] = "sounds/powergenfan.wav";` `void UpdateFanSound();` (setzt oder nimmt den Ton nach Sektor und Zustand, höchstens einer), `bool IsFanSoundOn();`
  - `Soldier_Init_List.h`: `void RemoveEnemyDetailedPlacements();`
  - `UB_World.h`: `TileSetID FallbackTileset(TileSetID map_tileset, UINT32 tile_type);` (Entscheidung 11).
  - `UB_StrategicAI.h`: `bool IsAutoResolveForbidden(SGPSector const& sector, bool player_attacks);` (ersetzt die Fassung mit einem Parameter).

- [x] **Step 1: Failing Unit-Tests:** `FanSoundGridNo({13,10,0}, Running) == 10979`, `({14,10,1}, Running) == 19749`, `({14,10,1}, Stopped)`, `({13,10,0}, Stopped)`, `({13,10,0}, BlownUp)` und `({7,8,0}, Running)` leer; `FallbackTileset(1, P2ITEMS) == GENERIC_1`, `FallbackTileset(1, SPECIALTILES) == DEFAULT_JA25_TILESET`, `FallbackTileset(50, P2ITEMS) == DEFAULT_JA25_TILESET`, `FallbackTileset(55, P2ITEMS) == DEFAULT_JA25_TILESET`; `IsAutoResolveForbidden({9,8,0}, true)` wahr, `({9,8,0}, false)` falsch, `({15,11,0}, false)` und `({15,11,1}, false)` wahr.
- [x] **Step 2: Failing Selbsttests:** `fan` erweitert: Beim Betreten von J13 genau ein Geräusch `FAN_SOUND` (über `gOnSampleFromFile` und `IsFanSoundOn()`), nach dem Anhalten keins, nach dem Wiederanlaufen wieder eins; Speichern und Laden in J13 → genau eins; Gang nach J14-1 bei laufendem Ventilator → eins, bei angehaltenem keins; zurück nach J13 nie zwei. `fanblast`: nach dem Sprengen keins, auch nach Laden. Neuer Test `detailplacements` (nur UB): H9 räumen und als befreit merken (`SetSectorOwned`), Gegner wieder in `SectorInfo` setzen, H9 betreten → kein Platz des Feindteams hat eine Detail-Platzierung, die Gegner stehen da; ein nie befreiter Sektor (H8) behält sie. `items` erweitert: in I13-1 kommen `P2ITEMS` aus Tileset 0 und `SPECIALTILES` aus 50, in H7 alle fehlenden aus 50; mit `-` unverändert. `autoresolve-retreat` erweitert: Spieler greift an → Autoresolve-Knopf gesperrt. Mit `-`: kein Positionsgeräusch aus Datei, Platzierungen und Autoresolve wie bisher.
- [x] **Step 3: Lauf bestätigt das Fehlschlagen.**
- [x] **Step 4: Umsetzen** (Entscheidungen 9-12). Den Ton beim Leeren der Welt (`TrashWorld`) und vor dem Laden abräumen; `UpdateFanSound()` dort aufrufen, wo `ApplyFanToLoadedMap` und die Zustandswechsel des Ventilators liegen, und nach dem Betreten von J14-1.
- [x] **Step 5: Unit-Tests, `fan`, `fan-hard`, `fanblast`, `gate`, `detailplacements`, `items`, `maps`, `mapsurvey`, `autoresolve-retreat`, `counterattack`, `h7attack`, `attack-k15-1`, `attack-underground-saveload` mit und ohne UB grün.**
- [x] **Step 6: Commit** `Play the fan of Unfinished Business, drop the detailed placements of retaken sectors and fall back to tileset 0 as there`.

### Task 4: Selbsttests stabil und aufgeräumt

**Files:**
- Create: `src/game/SelfTest_Helpers.{h,cc}` (gemeinsame Hilfen; CMakeLists)
- Modify: `src/game/SelfTest.cc` (Fristmeldung, `quietweek`), `SelfTest_Hiring.{h,cc}`, die Dateien mit doppelten Hilfen, `UB_StrategicAI.cc` (`ApproachOf`), `docs/unfinished-business/README.md` (Testliste)

**Interfaces:**
- Produces (`SelfTest_Helpers.h`, Namensraum `SelfTest`): die Hilfen, die mindestens dreimal gleich vorkommen, mit der Signatur der häufigsten Fassung: `RecordQuote`/`HasSaid` (Zitate über `gOnCharacterDialogue`), `KillEnemies()`, `IsBattleOver()`, `IsExplosionOver()`, `CountMails()`, `Save(name)`/`Load(name)`, `QuietFaces()` (Sprüche überspringen wie in den Global Constraints). Abweichende Fassungen bleiben in ihrer Datei.

- [x] **Step 1: Fristmeldung:** Läuft ein Test in die Frist („not finished after …“), schreibt er vorher ins Spielprotokoll: Bildschirm, Phase des Tests (jede Phase meldet sich mit `SelfTest::Phase(name)`), `gfLockPauseState` und Grund, Länge der Dialogwarteschlange, sprechendes Gesicht, offenes Fenster, Zeitkompression. Gilt für alle Tests (auch für die Pausensperre auf der Karte aus Etappe 3).
- [x] **Step 2: `hiring` mit UB 20-mal laufen lassen**, bis der Fehlschlag kommt; aus dem Protokoll (Step 1) den Grund finden (superpowers:systematic-debugging). Den Grund beheben, nicht die Frist erhöhen. Wartet eine Phase mit Bildzählern, wird sie auf eine Frist mit `GetJA2Clock()` umgestellt. Specks vier Besuche kommen in einen eigenen Test `hiring-speck` (offener Punkt aus 4f, 53 s). Liegt der Grund in JA2: eigener Commit, progress.md „Fehler von JA2, hier behoben“.
- [x] **Step 3: `firstbattle` mit UB 30-mal**, ebenso: Grund aus dem Protokoll, beheben. Kommt er in 30 Läufen nicht, bleibt der Punkt mit der neuen Fristmeldung offen (Übertragsliste).
- [x] **Step 4: `quietweek`:** Die Angriffe von UB werden nur während der acht Tage zurückgehalten und danach wiederhergestellt: `last_battle` auf den Wert von vorher, `EVENT_UB_ATTACK_START_SECTOR` über die gewöhnliche Planung wieder eingeplant (Prüfung: das Ereignis steht wieder in der Liste). Gegnergruppen und Kampagne (`DescribeCampaign()`) werden jede Stunde geprüft, nicht nur am Ende; Quest 24 läuft die ganze Zeit (`QUESTINPROGRESS`), keine JA2-Quest beginnt.
- [x] **Step 5: Doppelte Hilfen** nach `SelfTest_Helpers` (nur identische Fassungen, jede Datei danach ohne eigene Kopie), Kommentar in `ApproachOf`, dass der Rückfall nie erreicht wird. `missileswitch`: die 500 ms Spielraum als Frist auf `GetJA2Clock()`.
- [x] **Step 6: Grün:** `hiring` 20-mal, `hiring-speck`, `firstbattle` 30-mal, `quietweek`, dazu jeder Test, dessen Datei Step 5 geändert hat, mit und ohne UB. README-Testliste (`hiring`, `hiring-speck`, `quietweek`, `p2rules`, `detailplacements`).
- [x] **Step 7: Commit(s)** `Report the state of a self test that runs out of time`, `Fix the rare failure of the hiring test` (Titel nach dem Grund), `Hold back the attacks of Unfinished Business only during the quiet week`, `Share the helpers of the self tests`.

### Task 5: Nur zu prüfende Zeilen der Patch-Tabelle

**Files:**
- Modify: nur, wenn die Prüfung eine Lücke findet (dann eigener Commit mit Test); sonst nichts im Code. Ergebnis in die Übertragsliste.

- [x] **Step 1: PATCH061:** jede Datei mit UB-eigenem Namen in den UB-Bibliotheken (`*25*`, `JA25*`, `nolaptop.edt`; `BINARYDATA.SLF`, `INTERFACE.SLF`, `NPCDATA.SLF` u. a.) gegen den Fork: wird sie gelesen (`UB::DataFile`, eigener Pfad) oder ist sie unbenutzt und warum. Eine gelesene JA2-Datei, deren UB-Gegenstück unbenutzt bleibt, ist eine Lücke.
- [x] **Step 2: PATCH169:** jeder `DQ_*`-Fall von `DelayedMercQuote` des Originals mit seinem Ort im Fork (`UB::SayDelayedMercQuote`, eigener Weg seit 3c/5e/5f oder „nie eingeplant“).
- [x] **Step 3: PATCH096, PATCH128, PATCH147, PATCH108:** gegen den jeweiligen Vergleichscommit, jede Änderung mit dem Commit im Fork. PATCH108 nach Task 3.
- [x] **Step 4: Ergebnis:** jede Zeile mit Commits für Task 6; eine gefundene Lücke wird behoben (Test, Commit `Read <file> of Unfinished Business` o. ä.) oder als Grund für „weggelassen“ notiert.

### Task 6: Patch-Tabelle, Spielstände, Dokumentation, Abnahme

**Files:**
- Modify: `docs/unfinished-business/progress.md`, `README.md`, `naechste-schritte.md`, `UnfinishedBusiness_unittest.cc` (nur falls ein Test die Version prüft: bleibt 15)

**Interfaces:**
- Consumes: alles aus Task 1-5, die Übertragsliste.

- [x] **Step 1: Prüfen statt Version erhöhen** (Entscheidung 16): `git diff` seit dem Plan zeigt keinen neuen `ub.*`-Schlüssel, nichts Neues außerhalb von `ub.*` beim neuen Spiel oder an einem einmaligen Auslöser, keine Änderung am Lesen der Skripte. `migration` grün (Versionen 11-15 lesbar), ein Spielstand von 5f lädt in J13 mit Ventilator-Ton.
- [x] **Step 2: Patch-Tabelle:** jede Zeile „erledigt“ (mit Commits) oder „weggelassen“ (mit Grund aus Entscheidung 13, 5 oder Task 5); keine Zeile „offen“. Zähler über der Tabelle neu (P1, P2, P0). `grep -c '| offen |' progress.md` gibt 0.
- [x] **Step 3: progress.md** neuer Abschnitt „Etappe 5g“ über 5f: Regeln mit Zahlen (Entscheidungen 1-6, 9-12); behoben: Stein `ROCK2`, Ton bei angehaltenem Ventilator in J14-1; berichtigt: Tarnung 3, Moral −1 (Zeilen der Tabelle meinten den Fork); Tabelle aus Task 2 Step 1 (JA2-Figuren in UB-Plätzen); Bekannte Grenzen „Tileset 1“ und „Vorteile der VAL“ in 4b anpassen; Punkte der Übertragsliste. Unter „Fehler von JA2, hier behoben“ ein JA2-Fehler aus Task 4, falls es einen gab (mit Hinweis auf `ios-port`).
- [x] **Step 4: README:** neue und geänderte Tests; Sichtprüfung: Ventilator hören (J13, J14-1, Anhalten, Sprengen), Zivilisten ohne Kinder und ihre Zitate in I9/I10, Gegenstände auf dem Boden in I13-1 und J13-1, Zeichnen der Söldner am Ventilator (weggelassen, ansehen).
- [x] **Step 5: naechste-schritte.md:** 5g fertig, als Nächstes 5h (Durchspielen) und Etappe 6; jeder offene Punkt aus 5a-5f und den Etappen 3-4 mit Stand: erledigt in 5g, bleibt mit Grund (Entscheidung 15), oder Sichtprüfung für den Nutzer; „Gesammelte Punkte“ und „Zurückgestellt“ (`quietweek`) abhaken. Die Frage zur Zeile 0 des JA2-Abspanns bleibt als Frage an den Nutzer stehen.
- [x] **Step 6: Gesamtabnahme:** voller Build ohne neue Warnungen und mit `-Werror=narrowing`, `cargo test --workspace`, alle Unit-Tests, alle Selbsttests mit und ohne UB (README-Liste), ein JA2-Spielstand lädt.
- [x] **Step 7: Commit** `Document the last rules of Unfinished Business and close the patch table`.
