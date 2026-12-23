# Unfinished Business, Etappe 5d (Manuel, Biggens, Tex) – Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Die drei Begleiter von UB lassen sich wie im ausgelieferten Spiel treffen und anwerben: Manuel steht in H10 oder I9 (was zuerst betreten wird), Tex kommt aus Bettys Toilette, stellt sich mit Betty vor und tarnt sich beim Anwerben, Biggens nimmt seine einmalige Gebühr über das Gespräch und sprengt sonst den Mineneingang in I13; die Söldner von UB kommentieren jedes Anwerben.

**Architecture:** Ein neues UB-Modul `UB_Companions` (Plätze, Verlassen der Karte, Zitate beim Anwerben, Tex, Biggens' Gebühr, Bomben und Mineneingang). JA2-Dateien bekommen nur Aufrufe hinter `UB::IsActive()`; einzige neue JA2-Nummer ist der Kartentyp `SLM_REMOVE_EXIT_GRID` (wird nur mit UB geschrieben). Zustand unter `ub.*`; `STATE_VERSION` 14 mit einem Migrationsschritt für Plätze, die ein Spielstand schon hinter sich hat, und Biggens' Fakten.

**Tech Stack:** C++20, GoogleTest, Selbsttests

**Spec:** `docs/superpowers/specs/2026-12-13-unfinished-business-design.md` (Etappe 5); Überblick und Nutzerentscheidungen im Plan von 5a, Spielstandregeln in `docs/unfinished-business/progress.md` (5a, Regeln 1-5), Stand nach 5c in `progress.md` (5c) und `naechste-schritte.md` („Offene Punkte aus 5c“, „Migrationsschritte … 5d“).

**Vorlage (ausgelieferte Fassung):** `Strategic/strategicmap.c` (921-923, 1424-1463, 3330-3350, 5320-5370), `Tactical/Interface Dialogue.c` (2041-2060, 4330-4352, 4506-4512, 4619-4645, 5363-5480, 5522-5560, 5594-5613), `TileEngine/Explosion Control.c` (527-533, 2808-2827, 3594-3627), `TileEngine/SaveLoadMap.c` (Enum, 290-296, 906-926), `Tactical/Ja25_Tactical.c` (410-419, 746-815), `Tactical/Faces.c` (288-293, 503-509), `Tactical/Soldier Profile.c` (994-998, 1082), `Strategic/Merc Contract.c` (`StrategicRemoveMerc`, PATCH143), `gamescreen.c` (642), `Strategic/Game Init.c` (490). Vergleichscommits: PATCH142 ebf63d24, PATCH143 3d8d4c82, PATCH187 3b52b454, PATCH194 59c7c187.

## Global Constraints

- Ohne aktive UB-Mod bleibt JA2 unverändert.
- UB nur über `UB::IsActive()`/`UB::IsEnabledIn()`.
- Spielstände ab Version 11 bleiben lesbar (Migration, nie Ablehnung älterer ≥11); neue ub.*-Schlüssel mit Standardwerten.
- Zahlen 1:1 aus UB; offensichtliche Fehler des Originals beheben und in progress.md dokumentieren.
- Keine Originaltexte im Repo (Strings aus den UB-Daten laden), keine persönlichen Pfade in Docs.
- Tabs.
- Commits als yoshi5534 <yoshi5534@users.noreply.github.com> mit Trailer "Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>".
- Vor iOS-relevantem Code: -Werror=narrowing.
- Wie 5a-5c: Branch `feature/unfinished-business`, kein Upstream-PR, `ios-port` nicht mergen, Push nach Abschluss. John Kulba und der Import aus JA2-Spielständen bleiben draußen (Nutzerentscheidung 2026-12-20).

## Entscheidungen

1. **Skripte statt Code, wo das Original es so macht.** Die Abläufe stehen in den UB-Skripten (aus `NPCDATA.SLF` gelesen, seit 5a mit Fakten 400-431): Tex r7 (Spülen `-307`, geht zu 13374, UI aus über Betty r11), r8 (an 13374: Spruch 13, Betty r12, Aktion 308), r9, r12 (Fakt 404, Aktion 309), r15 (Spruch 20, Anwerben); Betty r11-r13 (Fakt 402, Sprüche 35-37, UI aus/an); Biggens r9/r19 (Aktion 212), r1 (Anwerben, Fakt 429), r0 (Spruch 24, Fakt 427, feindlich), r3/r21 (geht zu 15621), r15 (an 15621: Aktion 305), r16/r17 (Aktionsgegenstände); Manuel r15/r17/r18 (Anwerben). Code kommt nur für die Aktionen 305, 307-309, die Antwort auf 212 (211 gleich), die Aktionsgegenstände 25/26 und das, was das Original außerhalb der Skripte tut.
2. **Bettys Sprüche 35-37 sind Skriptsprüche**, Einträge 11-13 von Betty, kein Handelsbildschirm. Das Original definiert `SK_QUOTES_INTRO_TO_TEX` (35-37), benutzt sie aber nirgends. In `ShopKeeper_Interface.cc` kommt nichts dazu; in progress.md berichtigen (5c-Notiz „Texs Vorstellung im Handelsbildschirm“).
3. **Plätze beim ersten Betreten** (`ShouldNpcBeAddedToSector`): beim Laden einer Taktikkarte, nicht beim Laden eines Spielstands, vor `EnterSector`. Manuel: H10 oder I9 an der Oberfläche, was zuerst kommt, Profilsektor auf diesen Sektor. Tex: I10 an der Oberfläche, nur mit Fakt 402. Merker `ub.npc.placed` (int32, Bits wie `fNpcHasBeenAdded`: `0x01` Manuel, `0x02` Tex; `0x04` John Kulba bleibt frei). Fakt 402 setzt das Spiel seit 5a beim neuen Spiel (`Game_Init.cc`), er bleibt wie im Original immer gesetzt.
4. **Verlassen der Karte** (`HandleQuestCodeOnSectorExit`): Verlässt der Trupp den Sektor von Manuel oder Tex (an der Oberfläche), und die Figur ist nicht im Team und `ubLastDateSpokenTo != 0`, wird ihr Profilsektor geleert. Tex' Aktion 308 setzt `ubLastDateSpokenTo = GetWorldDay()`.
5. **Fehler des Originals behoben: Bettys Eintrag 11 ohne Tex.** Er schaltet die Oberfläche aus und stößt Tex r7 an; ist Tex nicht lebend und nicht angeworben im geladenen Sektor (tot, angeworben, gegangen, noch nicht erschienen), bleibt die Oberfläche gesperrt. Mit UB gilt Bettys Eintrag 11 nur, wenn Tex' Soldat im geladenen Sektor lebt und nicht zum Team gehört (`UB::IsRecordAllowed` in `NPCConsiderQuote`). Fakt 402 bleibt unverändert.
6. **Tex' Tarnung:** Aktion 309: Soldat `bCamo = 100`, `CreateSoldierPalettes`, Profil `bSkillTrait2 = CAMOUFLAGED`, Gesprächsmenü schließen, `TriggerNPCRecord(TEX, 15)`. `RecruitRPC` setzt für Tex vor dem Teamwechsel ebenfalls `CAMOUFLAGED`. Großes Gesicht mit Tarnung: `faces/b64c.sti`, Augen 13/34, Mund 13/55 (nur wo das Original sie setzt: großes Gesicht, nicht der Zweig der kleinen RPC-Gesichter). **Beim Ende des Vertrags** (`StrategicRemoveMerc`) setzt das Original `NO_SKILLTRAIT`; hier kommt der Wert zurück, den Tex vor der Tarnung hatte (gemerkt unter `ub.tex.trait2` beim ersten Setzen der Tarnung, Standard `NO_SKILLTRAIT`). Ist er laut Daten `NO_SKILLTRAIT`, ist das gleich dem Original; sonst als behobenen Fehler dokumentieren (der Test meldet den Wert).
7. **Aktion 307:** `PlayJA2SampleFromFile("sounds/toiletflush.wav", HIGHVOLUME, 1, MIDDLEPAN)` (Datei liegt in `SOUNDS.SLF` von UB).
8. **Biggens' Gebühr (Aktionen 211/212 mit UB):** Die Frage zeigt den neuen String `NS_UB_HIRE_FOR_ONE_TIME_FEE` (eigener Wortlaut EN/DE, sonst Englisch; der UB-Text ist Programmtext des Originals) mit Spitzname und `sSalary`. „Ja“ und Konto ≥ `sSalary`: `AddTransactionToPlayersBook(PAYMENT_TO_NPC, profile, GetWorldTotalMin(), -sSalary)`, `TriggerNPCRecord(profile, 1)`, bei Biggens Fakt 421. „Ja“ und zu wenig Geld: nichts gebucht, im nächsten Bild der Spielansicht ein OK-Fenster `NS_UB_CANNOT_AFFORD_NPC` (eigener Wortlaut, mit Spitzname); sein Schließen löst Eintrag 0 der Figur aus (das Original nimmt fest Biggens, hier die Figur des Gesprächs). „Nein“: Eintrag 0. Ohne UB bleibt der Zweig von JA2 (Eintrag 1/0, Tagessatz). Der Merker für das Fenster ist nicht gespeichert (es kommt im nächsten Bild). Nach Entlassung fragt Biggens' Eintrag 20 erneut und kassiert erneut (ausgeliefertes Verhalten, dokumentieren).
9. **Fakt 423** wird gesetzt, wenn der Ventilator in J13 stoppt und Biggens in diesem Moment im Team ist (an der Stelle von `SetFactTrue(FACT_FAN_STOPPPED)` in `UB_MainQuest.cc`), wie im Original nicht nachträglich.
10. **Aktionsgegenstände 25/26** (`ACTION_ITEM_BIGGENS_BOMBS`/`_WARNING`): nur wenn Biggens weder im Team noch tot ist und Eintrag 17 bzw. 16 noch nicht gesagt hat: der Söldner auf dem Feld bleibt stehen (`EVENT_StopMerc`), `TriggerNPCRecord(BIGGENS, 17)` bzw. `16`.
11. **Aktion 305:** `SetOffBombsByFrequency(Biggens-Soldat oder nullptr, FIRST_MAP_PLACED_FREQUENCY + 1)`.
12. **Einsturz des Mineneingangs:** Eine Explosion ohne Verursacher (`owner == nullptr`, also Kartenbomben) auf 12421 in I13 an der Oberfläche ruft `UB::CollapseMineEntrance()`, einmal je Spiel (`ub.biggens.detonated`): mit `ApplyMapChangesToMapTempFile`: Struktur `FIRSTOSTRUCT`/1 auf 12745 (`AddStructToHead`, Feld aufgedeckt, Bewegungskosten Radius 5 neu, Neuzeichnen), Ausgänge 12422 und 12423 aus der Welt und per `SLM_REMOVE_EXIT_GRID` aus der Temp-Datei von I13; in I13-1: auf 13057 `FIRSTDECORATIONS` 1 → 5, auf 12897 2 → 6 (`RemoveStructFromUnLoadedMapTempFile`/`AddStructToUnLoadedMapTempFile`), Ausgang 12897 entfernt. **`SLM_REMOVE_EXIT_GRID`** kommt nach `SLM_WINDOW_HIT` (Wert 22 wie im Original), `LoadAllMapChangesFromMapTempFileAndApplyThem` entfernt den Ausgang und schreibt den Eintrag zurück; neue Funktion `AddRemoveExitGridToUnloadedMapTempFile(GridNo, SGPSector const&)` (nichts beim Laden eines Spielstands). Nur UB schreibt diesen Typ.
13. **Ausgang der Mine gesperrt:** In I13 an der Oberfläche liefert `OKForSectorExit` für einen Ausgang `FALSE`, solange Biggens nicht im Team ist und der Eingang nicht eingestürzt ist. **Fehler des Originals behoben:** Es prüft nur 12422, über 12423 kam man an den Bomben vorbei (der Kommentar des Originals will genau das verhindern); jetzt beide. Der Test prüft, dass beide nach I13-1 führen; sonst gilt die Datei und der Plan war falsch (melden).
14. **Zitate beim Anwerben (PATCH194):** Am Ende von `RecruitRPC`: Manuel `QUOTE_PRECEDENT_TO_REPEATING_ONESELF`, Biggens `QUOTE_REFUSAL_TO_JOIN_LACK_OF_FUNDS`, Tex `QUOTE_DEATH_RATE_RENEWAL`; John Kulba entfällt. Reihenfolge: alle aus `UB::QualifiedMercsInSector()` außer Gaston und dem Angeworbenen in Teamreihenfolge, dann Gaston (wenn darunter), zuletzt der Angeworbene.
15. **Rudy** braucht keinen Code: seine Einträge laufen seit 5a, die Fakten 421/423 setzt jetzt das Spiel.
16. **`STATE_VERSION` 14, Mod 0.14.0.** Nötig nach Regel 2: Plätze von Manuel und Tex (Profilsektor) und Fakt 421 liegen außerhalb von `ub.*`, und Spielstände von 5a-5c haben I10, I9 oder H10 meist schon betreten bzw. Biggens ohne Gebühr angeworben. `MigrateTo14` nach `MigrateTo13` (Task 6).

## Review Focus

1. **Bettys Vorstellung ohne Tex** (tot, angeworben, gegangen, Spielstand in I10 geladen, in dem Tex erst beim nächsten Betreten erscheint): kein Spruch 35, Oberfläche nicht gesperrt (`ENGAGED_IN_CONV` aus). Test in Task 3.
2. **Gebühr genau einmal:** genug Geld → eine Buchung; zu wenig → keine Buchung, Fenster, Eintrag 0; „Nein“ → Eintrag 0; erneutes Gespräch nach dem Anwerben und Speichern/Laden → keine zweite Buchung. Test in Task 4.
3. **Einsturz bleibt:** nach Speichern/Laden, erneutem Betreten von I13 und erstem Betreten von I13-1; eine zweite Explosion auf 12421 ändert nichts; eine Explosion eines Söldners dort lässt den Eingang stehen. Test in Task 5.
4. **Plätze nur beim ersten Betreten:** Laden eines Spielstands in H10/I9/I10 setzt niemanden; Manuel nie in beiden Sektoren; Tex nach Weggang, Anwerben oder Tod nicht wieder. Tests in Task 2 und 6.
5. **JA2 ohne UB:** Dimitri, Devin und Slay auf den Plätzen 60, 61, 64 (Anwerben, Gesichter, Fähigkeiten), Zahlungsfrage 211/212 mit Tagessatz, Ausgänge, Temp-Dateien der Karten, Aktionsgegenstände 25/26 und Zitate bleiben unverändert. Jeder Task prüft mit `-`.

---

### Task 1: Zitate beim Anwerben (PATCH194)

**Files:**
- Create: `src/game/UnfinishedBusiness/UB_Companions.{h,cc}`, `UB_Companions_unittest.cc` (CMakeLists ergänzen)
- Modify: `src/game/Tactical/Soldier_Profile.cc` (`RecruitRPC`, nach `DirtyMercPanelInterface`, vor dem Rückgabewert)
- Test: neuer Selbsttest `recruit` (`src/game/SelfTest_Recruit.{h,cc}`, Eintrag in `SelfTest.cc`, `src/game/CMakeLists.txt`)

**Interfaces:**
- Produces (`UB_Companions.h`):
  - `std::optional<UINT16> UB::HireQuoteOf(UINT8 profile)` – Entscheidung 14, sonst leer.
  - `std::vector<UINT8> UB::HireQuoteOrder(std::vector<UINT8> const& qualified_in_team_order, UINT8 hired)` – reine Funktion, Reihenfolge aus Entscheidung 14 (der Angeworbene zuletzt, auch wenn er nicht in der Liste steht).
  - `void UB::GreetRecruitedCharacter(SOLDIERTYPE& s)` – stellt die Zitate in die Warteschlange (`TacticalCharacterDialogue`). Nur mit UB aufrufen.

- [x] **Step 1: Failing Unit-Tests** `UBCompanions.*`: `HireQuoteOf(MANUEL) == QUOTE_PRECEDENT_TO_REPEATING_ONESELF`, `BIGGENS` → `QUOTE_REFUSAL_TO_JOIN_LACK_OF_FUNDS`, `TEX` → `QUOTE_DEATH_RATE_RENEWAL`, `62` und `GASTON` → leer; `HireQuoteOrder({51, GASTON, STOGIE, MANUEL}, MANUEL) == {51, STOGIE, GASTON, MANUEL}`; ohne Gaston `{STOGIE}` → `{STOGIE, MANUEL}`; leer → `{MANUEL}`.
- [x] **Step 2: Failing Selbsttest `recruit`, Teil 1** (Weg wie `SelfTest::AddDealer` in `laptopquest`): Trupp mit I.M.P.-Charakter, Gaston, Stogie und einem A.I.M.-Söldner im geladenen Sektor; Manuel per `RecruitRPC`: Warteschlange I.M.P., Stogie, Gaston, Manuel, alle mit Manuels Zitat, der A.I.M.-Söldner sagt nichts. Gaston nicht im Sektor → er fehlt. Mit `-` (JA2): Dimitri anwerben bringt keines dieser Zitate.
- [x] **Step 3: Lauf bestätigt das Fehlschlagen.**
- [x] **Step 4: Umsetzen** (Entscheidung 14).
- [x] **Step 5: Unit-Tests, `recruit`, `hiring`, `characters` mit und ohne UB grün.**
- [x] **Step 6: Commit** `Let the mercs of Unfinished Business greet a hired character`.

### Task 2: Manuel und Tex auf der Karte

**Files:**
- Modify: `UB_Companions.{h,cc}`, `src/game/Strategic/StrategicMap.cc` (`SetCurrentWorldSector`: im Zweig ohne `LOADING_SAVED_GAME` vor `EnterSector`; `HandleQuestCodeOnSectorExit` am Ende)
- Test: `UB_Companions_unittest.cc`, `SelfTest_Recruit.cc`

**Interfaces:**
- Produces:
  - `constexpr UINT8 UB::PLACED_MANUEL = 0x01, UB::PLACED_TEX = 0x02;`, Schlüssel `ub.npc.placed`.
  - `UINT8 UB::CompanionsToPlace(SGPSector const& entered, UINT8 placed, bool tex_in_store)` – reine Funktion, Bits aus Entscheidung 3.
  - `void UB::PlaceCompanionsOnFirstEntry(SGPSector const& entered)` – setzt Profilsektoren und Merker.
  - `void UB::OnQuestCodeSectorExit(SGPSector const& old)` – Entscheidung 4.
  - `void UB::PlaceCompanion(UINT8 profile, SGPSector const& sector)` – auch für Task 6.

- [x] **Step 1: Failing Unit-Tests:** `CompanionsToPlace(H10, 0, true) == PLACED_MANUEL`; `I9` → `PLACED_MANUEL`; `I9` mit `placed = PLACED_MANUEL` → 0; `H10-1` (z = 1) → 0; `I10, 0, true` → `PLACED_TEX`; `I10, 0, false` → 0; `I10, PLACED_TEX, true` → 0; `H7` → 0.
- [x] **Step 2: Failing Selbsttest `recruit`, Teil 2:** Neues UB-Spiel, H10 zuerst taktisch betreten: Manuels Profilsektor H10, sein Soldat steht dort, Bit gesetzt; danach I9: kein Manuel. Neues Spiel mit I9 zuerst: Manuel in I9, H10 später ohne Manuel. Spielstand in H10 vor dem ersten Betreten anlegen, in H10 laden (`LOADING_SAVED_GAME`): niemand wird gesetzt. Manuel ansprechen (Gespräch mit `APPROACH_FRIENDLY`, nicht anwerben), Sektor verlassen: Profilsektor leer, erneutes Betreten ohne Manuel. I10 betreten: Tex steht in I10 (Soldat lebt, nicht im Team). Stellt sich heraus, dass H10 oder I10 keinen Platz für das Profil haben, gilt die Karte, melden. Mit `-` (JA2): H10/I9/I10 betreten ändert die Profile 60 und 64 nicht.
- [x] **Step 3: Lauf bestätigt das Fehlschlagen.**
- [x] **Step 4: Umsetzen** (Entscheidungen 3, 4).
- [x] **Step 5: Unit-Tests, `recruit`, `bloodcats-betty`, `dealers` mit und ohne UB grün.**
- [x] **Step 6: Commit** `Place Manuel and Tex on the sectors entered first`.

### Task 3: Tex – Vorstellung, Aktionen 307-309, Tarnung

**Files:**
- Modify: `UB_Companions.{h,cc}`, `src/game/UnfinishedBusiness/UB_Dialogue.cc` (307-309; `Later()` entfernen, wenn unbenutzt), `src/game/TacticalAI/NPC.cc` (`NPCConsiderQuote`), `src/game/Tactical/Faces.cc` (`InitFace`, `GetFaceRelativeCoordinates`), `Soldier_Profile.cc` (`RecruitRPC` vor `ChangeSoldierTeam`), `src/game/Strategic/Merc_Contract.cc` (`StrategicRemoveMerc`), `SelfTest_Dialogue.cc` (305/307-309 aus der Schleife „ändert noch nichts“)
- Test: `SelfTest_Recruit.cc`, `SelfTest_BloodcatsBetty.cc`

**Interfaces:**
- Produces:
  - `void UB::FlushTexsToilet()` (307), `void UB::MarkTexIntroduced()` (308), `void UB::CamouflageTex()` (309) – Entscheidungen 4, 6, 7.
  - `bool UB::IsRecordAllowed(UINT8 npc, UINT8 record)` – Entscheidung 5; `false` nur für Betty r11 ohne Tex.
  - `bool UB::HasCamouflagedFace(UINT8 profile)`; `constexpr char UB::TEX_CAMO_FACE[] = FACESDIR "/b64c.sti"`; Augen `{13, 34}`, Mund `{13, 55}`.
  - `void UB::BeforeRPCRecruited(UINT8 profile)`, `void UB::OnMercRemoved(SOLDIERTYPE const&)` – Tex' Fähigkeit (Entscheidung 6, Schlüssel `ub.tex.trait2`).

- [x] **Step 1: Failing Selbsttest `recruit`, Teil 3:** In I10 Betty ansprechen: Sprüche in dieser Reihenfolge Betty 35, Tex 13, Betty 36, Tex 14, Betty 37; Tex hat 13374 erreicht; danach `ENGAGED_IN_CONV` aus und Tex' `ubLastDateSpokenTo` = heutiger Tag. Ein Tex-Video bei Betty kaufen (Fakt 404), Tex mit `APPROACH_RECRUIT` ansprechen: Tex genau einmal im Team, `bCamo == 100`, Profil `bSkillTrait2 == CAMOUFLAGED`, `HasCamouflagedFace(TEX)`, Gesicht mit `FACE_BIGFACE` lädt `b64c.sti` mit Augen 13/34 und Mund 13/55, Zitate aus Task 1 mit Tex zuletzt. Tex entlassen (`StrategicRemoveMerc`): Fähigkeit 2 wie vor der Tarnung (Test schreibt den Datenwert ins Protokoll). Zweites Spiel: Tex vor dem ersten Gespräch mit Betty töten, Betty ansprechen: kein Spruch 35, `ENGAGED_IN_CONV` aus, Oberfläche bedienbar. Drittes Spiel: Tex anwerben, ohne mit Betty gesprochen zu haben, dann Betty: dasselbe.
- [x] **Step 2: `bloodcats-betty` erweitert** (offener Punkt aus 5c): Trupp mit Tex und einem zweiten qualifizierten Söldner; nach der letzten Katze sagt nie Tex den Spruch.
- [x] **Step 3: Mit `-` (JA2):** Slay anwerben: Fähigkeit 2 unverändert, Gesicht `b64.sti`; Devins Eintrag 11 unbeeinflusst von `IsRecordAllowed` (nicht aufgerufen).
- [x] **Step 4: Lauf bestätigt das Fehlschlagen.**
- [x] **Step 5: Umsetzen** (Entscheidungen 2, 4-7).
- [x] **Step 6: `recruit`, `bloodcats-betty`, `dialogue`, `dealers`, `hiring` mit und ohne UB grün.**
- [x] **Step 7: Commit** `Let Tex introduce himself with Betty and put on his camouflage`.

### Task 4: Biggens' Gebühr, Fakten 421 und 423

**Files:**
- Modify: `UB_Companions.{h,cc}`, `src/game/Tactical/Interface_Dialogue.cc` (Frage zu 211/212 und `DialogueMessageBoxCallBack`, UB-Zweig vorn), `src/game/GameScreen.cc` (neben `UB::HandleCrashScene()`), `src/game/UnfinishedBusiness/UB_MainQuest.cc` (Fakt 423), `src/externalized/content/NewStrings.h`, `assets/externalized/strings/new-strings-*.json` (alle acht)
- Test: `SelfTest_Recruit.cc`, `SelfTest_PowerPlant.cc` (`fan`)

**Interfaces:**
- Produces:
  - `NS_UB_HIRE_FOR_ONE_TIME_FEE` (zwei Platzhalter: Spitzname, Betrag), `NS_UB_CANNOT_AFFORD_NPC` (Spitzname).
  - `ST::string UB::HireForFeePrompt(UINT8 profile)`.
  - `void UB::OnPayingRPCAnswered(UINT8 profile, bool yes)` – Entscheidung 8.
  - `void UB::ShowPendingCannotAffordBox()` – jedes Bild der Spielansicht, nur mit UB.

- [x] **Step 1: Failing Selbsttest `recruit`, Teil 4:** Biggens in seinem Sektor mit `APPROACH_RECRUIT` (Einträge 12/18, dann 9 bzw. 19): Frage zeigt `NS_UB_HIRE_FOR_ONE_TIME_FEE` mit seinem Betrag. „Ja“ mit genug Geld: Konto genau um `sSalary` kleiner, genau ein `PAYMENT_TO_NPC` für Profil 61, Fakt 421, Biggens im Team, Zitate aus Task 1; erneut ansprechen, speichern, laden: keine zweite Buchung. Neues Spiel, Konto unter `sSalary`, „Ja“: nichts gebucht, OK-Fenster mit `NS_UB_CANNOT_AFFORD_NPC` und Biggens' Namen, nach OK hat Biggens Eintrag 0 gesagt (Fakt 427, er wird laut Skript feindlich). „Nein“: Eintrag 0, nichts gebucht. Fakt 421 gesetzt → Rudys Eintrag 5 erfüllt (Fakt-Bedingung). `hiring` (Biggens ohne Tagessatz) bleibt.
- [x] **Step 2: `fan` erweitert:** Biggens im Team, Ventilator stoppt → Fakt 423; ohne Biggens → nicht.
- [x] **Step 3: Mit `-` (JA2):** Frage mit `HIRE_PROMPT`, „Ja“ bucht nichts und löst Eintrag 1 aus, kein Fakt 421.
- [x] **Step 4: Lauf bestätigt das Fehlschlagen.**
- [x] **Step 5: Umsetzen** (Entscheidungen 8, 9, 15).
- [x] **Step 6: `recruit`, `fan`, `hiring`, `dialogue` mit und ohne UB grün.**
- [x] **Step 7: Commit** `Let Biggens take his fee once`.

### Task 5: Biggens' Bomben und der Mineneingang in I13

**Files:**
- Modify: `UB_Companions.{h,cc}`, `UB_Dialogue.cc` (305; `Later()` entfernen, falls noch da), `src/game/TileEngine/Explosion_Control.cc` (Aktionsgegenstände 25/26; `ExplosiveDamageStructureAtGridNo` neben `UB::OnStructureExplosion`), `src/game/TileEngine/SaveLoadMap.{h,cc}` (Entscheidung 12), `StrategicMap.cc` (`OKForSectorExit`, an der Stelle des Originals nach der Prüfung des gewählten Soldaten)
- Test: neuer Selbsttest `biggens-bombs` (`SelfTest_BiggensBombs.{h,cc}`), `UB_Companions_unittest.cc`

**Interfaces:**
- Produces:
  - `constexpr SGPSector UB::MINE_SECTOR{13, 9, 0}, UB::MINE_LEVEL{13, 9, 1}`; `MINE_ENTRANCE_BLAST_GRIDNO = 12421`, `MINE_EXIT_GRIDNOS[] = {12422, 12423}`, `COLLAPSED_ENTRANCE_GRIDNO = 12745`, `BIGGENS_BOMB_FREQUENCY = FIRST_MAP_PLACED_FREQUENCY + 1`.
  - `bool UB::IsMineExitBlocked(SGPSector const& sector, GridNo exit, bool biggens_on_team, bool collapsed)` – reine Funktion (Entscheidung 13).
  - `bool UB::ShouldStopOnBiggensActionItem(UINT8 record)`; `void UB::OnBiggensActionItem(GridNo, UINT8 record)` – Entscheidung 10.
  - `void UB::BiggensDetonatesBombs()` – 305.
  - `void UB::OnMineEntranceExplosion(GridNo, SOLDIERTYPE const* owner)`; `void UB::CollapseMineEntrance()`; `bool UB::IsMineEntranceCollapsed()` (`ub.biggens.detonated`).
  - `void AddRemoveExitGridToUnloadedMapTempFile(GridNo, SGPSector const&)` (`SaveLoadMap.h`).

- [x] **Step 1: Failing Unit-Tests:** `IsMineExitBlocked(I13, 12422, false, false)` und `12423` → true; mit `biggens_on_team` oder `collapsed` → false; `12424` → false; `I13-1` → false; anderer Sektor → false. `SLM_REMOVE_EXIT_GRID == 22`.
- [x] **Step 2: Failing Selbsttest `biggens-bombs`:** UB, I13 betreten. Vorher: Ausgänge auf 12422 und 12423 führen nach I13-1; es gibt Fernzünder-Bomben mit Frequenz 51; `OKForSectorExit(-1, g, …)` für beide `FALSE`. Ein Söldner auf dem Feld des Aktionsgegenstands 26 (im Test aus den Weltgegenständen gesucht): er hält, Biggens sagt Eintrag 16; noch einmal: nichts. Biggens auf 15621 setzen, `TriggerNPCRecord(BIGGENS, 15)`, Explosionen abwarten: `IsMineEntranceCollapsed()`, keine Ausgänge auf 12422/12423, Struktur auf 12745. I13 verlassen und wieder betreten sowie speichern und laden: unverändert. Trupp nach I13-1 setzen: kein Ausgang auf 12897, Dekorationen 5 auf 13057 und 6 auf 12897. Zweite Explosion auf 12421 ändert nichts. Neues Spiel: Söldner-Granate auf 12421 → Eingang steht; Biggens per Gebühr im Team → `OKForSectorExit` für beide wieder erlaubt. Mit `-` (JA2): I13 von JA2 ohne Sperre, Aktionsgegenstände 25/26 tun nichts, Temp-Dateien ohne Typ 22.
- [x] **Step 3: Lauf bestätigt das Fehlschlagen.**
- [x] **Step 4: Umsetzen** (Entscheidungen 10-13).
- [x] **Step 5: Unit-Tests, `biggens-bombs`, `fanblast`, `saveload`, `world` mit und ohne UB grün.**
- [x] **Step 6: Commit** `Let Biggens blow up the mine entrance in I13`.

### Task 6: Spielstände, Dokumentation, Abnahme

**Files:**
- Modify: `src/game/UnfinishedBusiness/UnfinishedBusiness.cc` (`MigrateTo14`), `UB_GameStart.h` (`STATE_VERSION` 14, Satz „14: With Manuel and Tex on their sectors, Biggens' fee and bombs.“), `UnfinishedBusiness_unittest.cc`, `assets/mods/unfinished-business/manifest.json` (`0.14.0`), Selbsttest `migration` (`SelfTest.cc`); `docs/unfinished-business/progress.md`, `README.md`, `naechste-schritte.md`

**Interfaces:**
- Consumes: `UB::PlaceCompanion`, `PLACED_*`, `ub.npc.placed` (Task 2).
- `static void MigrateTo14()`, nur mit Spielständen < 14: (a) Manuel-Bit fehlt: I9 oder H10 mit `SF_HAS_ENTERED_TACTICAL` → Bit setzen; nur H10 betreten, Manuel lebt, nie angeworben, Profilsektor I9 → Manuel nach H10. (b) Tex-Bit fehlt, Fakt 402, I10 betreten, Tex lebt und nie angeworben → `PlaceCompanion(TEX, I10)`, Bit. (c) Biggens angeworben (`PROFILE_MISC_FLAG_RECRUITED`) → Fakt 421 ohne Buchung; dazu im Team und Fakt 422 → Fakt 423. `ub.biggens.detonated` und `ub.tex.trait2` brauchen keinen Schritt (vor 5d taten 305/309 nichts).

- [x] **Step 1: Failing Tests:** Unit-Test `STATE_VERSION == 14`, 11 bis 14 lesbar. `migration`: Spielstand Version 13 nach Betreten von I10 → Tex in I10 nach dem nächsten Betreten, Bit gesetzt; erneut speichern und laden ändert nichts. Version 13 mit nur H10 betreten → Manuel in H10; mit I9 betreten → Manuel bleibt in I9. Version 13 mit angeworbenem Biggens → Fakt 421, Konto unverändert. Version 13, geladen in I10: Betty ansprechen sperrt die Oberfläche nicht (Review Focus 1).
- [x] **Step 2: Umsetzen** (Entscheidung 16).
- [x] **Step 3: Dokumentation:** `progress.md` neuer Abschnitt „Etappe 5d“ über 5c (Ablauf, Entscheidungen, behobene Fehler: Bettys Eintrag 11 ohne Tex, Ausgang 12423, Tex' Fähigkeit beim Ende des Vertrags (falls abweichend), Fenster „zu wenig Geld“ für die Figur des Gesprächs; berichtigt: 35-37 sind Skriptsprüche; neue Schlüssel und Schritt 13→14; Grenzen: Tex erscheint in einem in I10 geladenen alten Spielstand erst beim nächsten Betreten, hat Betty Eintrag 11 dort schon gesagt, kommt keine Vorstellung; blockierter Weg nach 13374 lässt die Oberfläche wie im Original gesperrt; erneutes Anwerben von Biggens kostet erneut); Patch-Tabelle: PATCH142, PATCH143, PATCH187, PATCH194 (59c7c187) erledigt, PATCH186 weggelassen (Nutzerentscheidung, kein Import), PATCH194 (c5401c2b) bleibt für 5e. `README.md`: Selbsttests `recruit`, `biggens-bombs` in Befehlsliste und Tabelle, `fan`, `bloodcats-betty`, `dialogue`, `migration` ergänzt; Sichtprüfung (Tex' Toilette und Gang, getarntes Gesicht, Biggens' Frage und Fenster DE/EN, Explosion und eingestürzter Eingang in I13 und I13-1). `naechste-schritte.md`: 5d fertig, weiter mit 5e, offene Punkte aus 5d.
- [x] **Step 4: Gesamtabnahme:** voller Build ohne neue Warnungen und mit `-Werror=narrowing`, `cargo test --workspace`, alle Unit-Tests, alle Selbsttests mit und ohne UB (README-Liste), ein JA2-Spielstand lädt.
- [x] **Step 5: Commit** `Document Manuel, Biggens and Tex of Unfinished Business`.
