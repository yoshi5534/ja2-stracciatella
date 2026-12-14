# Unfinished Business, Etappe 2a (Welt ohne Arulco) – Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Die Strategiekarte zeigt die Welt von UB, in jedem der 23 Sektoren stehen die Gegner aus dem UB-Code, und kein Ereignis aus Arulco tritt mehr auf.

**Architecture:** Was sich als Wert ausdrücken lässt, steht als JSON in der Mod. Was UB nur abschaltet, wird je Funktion ein Schalter in `game.json` mit JA2-Verhalten als Standard. Was UB anders rechnet (Gegnerzahlen an der Oberfläche, Besitz, Fortschritt), kommt in das Modul `src/game/UnfinishedBusiness/`.

**Tech Stack:** C++20, JSON mit Schemas in `rust/stracciatella/src/schemas/yaml/`, GoogleTest, Selbsttest aus Etappe 1

**Spec:** `docs/superpowers/specs/2026-12-13-unfinished-business-design.md` (Etappe 2, ohne Gegenangriffe)

Etappe 2 ist geteilt. Plan 2b folgt danach: Gegenangriffe („Strategic AI 2.5“, PATCH127/189/191/167), erster Angriff auf H7 und Gegnerstärke nach PATCH136.

## Global Constraints

- Branch `feature/unfinished-business`. Nicht mergen, nicht pushen, kein Upstream-PR.
- Commits als `yoshi5534 <yoshi5534@users.noreply.github.com>`. Keine Originaldateien aus JA2 oder UB, keine persönlichen Pfade in Commits und Dokumenten.
- Ohne aktive UB-Mod bleibt JA2 unverändert, auch beim Laden alter Spielstände. Das Dateiformat der Spielstände bleibt unverändert.
- UB wird nur über `UB::IsActive()` oder `UB::IsEnabledIn()` abgefragt. Für Abschaltungen gilt der Schalter, nicht `UB::IsActive()`.
- Ein Schalter pro Funktion, Standard ist immer das Verhalten von JA2. Fehlt der Schlüssel, gilt der Standard.
- Zustand im Spielstand liegt in `g_gameStates` mit dem Präfix `ub.`.
- Zahlen kommen 1:1 aus dem UB-Code. `a+Rb` heißt `a + Random(b)`, also höchstens `a+b-1`.
- Code-Stil der Nachbardateien: Tabs, keine Umformatierungen. Vor Cargo und CMake: `export PATH=$HOME/.cargo/bin:$PATH`.

## Review Focus

1. Sci-Fi-Modus in UB: keine Kreaturen, kein Kreaturen-Quest, keine alternativen Karten.
2. Ein Söldner verlässt den Trupp in einem beliebigen UB-Sektor: Die Ausrüstung bleibt dort liegen, keine Frage nach Drassen oder Omerta.
3. Landezone auf der Karte verschieben: nur in Sektoren, die in UB passierbar und im Besitz des Spielers sind.
4. Alle Söldner liegen am Boden: kein Verhör und kein Gefängnis in Arulco, der Verlust läuft wie ohne Gefangennahme.
5. Ein UB-Spielstand aus Etappe 1 wird geladen: verständliche Meldung statt Absturz oder halber Arulco-Welt.

## Die Welt von UB

**Bewegungskosten** (PATCH110, N/E/S/W/durch; alle anderen Sektoren überall `EDGEOFWORLD`)

| Sektor | N | E | S | W | durch |
|---|---|---|---|---|---|
| H7 | – | PLAINS | – | – | MOUNTAINS |
| H8 | – | PLAINS | – | PLAINS | MOUNTAINS |
| H9 | – | PLAINS | PLAINS | PLAINS | MOUNTAINS |
| H10 | – | – | DENSE | DENSE | SPARSE |
| H11 | – | – | TOWN | GROUNDBARRIER | TOWN |
| I9 | PLAINS | PLAINS | – | – | SPARSE |
| I10 | PLAINS | TOWN | – | PLAINS | TOWN |
| I11 | TOWN | PLAINS | PLAINS | TOWN | TOWN |
| I12 | – | PLAINS | PLAINS | PLAINS | DENSE |
| I13 | – | – | PLAINS | PLAINS | PLAINS |
| J11 | PLAINS | PLAINS | – | – | SPARSE |
| J12 | PLAINS | PLAINS | – | PLAINS | DENSE |
| J13 | PLAINS | – | GROUNDBARRIER | PLAINS | POWER_PLANT |
| K15 | – | – | – | GROUNDBARRIER | FINAL_COMPLEX |
| J14, K13, K14, K16, L15 | siehe UB-Datei | | | | GROUNDBARRIER |

Die JSON-Datei kennt je Kante nur einen Wert. Wo UB für beide Richtungen verschiedene Werte hat (H9/H10: PLAINS nach Osten, DENSE nach Westen), gilt der höhere. `MOUNTAINS`, `POWER_PLANT` und `FINAL_COMPLEX` gibt es nicht als Geländeart: als Kosten gilt `HILLS`, der angezeigte Name kommt aus `strategic-map-sectors-descriptions.json`. `P16` ist in UB ein Entwicklerrest und bleibt gesperrt.

**Gegner an der Oberfläche** (Soldaten / Elite; Verwaltungstruppen nur in H11 auf leicht: 1+R2)

| Sektor | leicht | mittel | schwer |
|---|---|---|---|
| H7 | 0 / 0 | 0 / 0 | 0 / 0 |
| H8 | 6+R4 / 0 | 13+R3 / 0 | 16+R6 / 2+R2 |
| H9 | 10+R5 / 1 | 16+R4 / 1 | 19+R4 / 3+R2 |
| H10 | 6+R5 / 0 | 9+R3 / 0 | 10+R4 / 2+R4 |
| H11 | 6+R3 / 0 | 8+R3 / 2+R2 | 10+R4 / 4+R3 |
| I9 | 6+R5 / 0 | 9+R4 / 0 | 10+R4 / 2+R4 |
| I10 | 13+R6 / 0 | 16+R4 / 1+R3 | 14+R4 / 5+R3 |
| I11 | 14+R7 / 0 | 16+R5 / 2+R2 | 14+R4 / 5+R4 |
| I12 | 8+R6 / 0 | 12+R5 / 2+R2 | 12+R6 / 3+R2 |
| I13 | 0 / 0 | 0 / 0 | 0 / 0 |
| J11 | 10+R6 / 0 | 10+R3 / 3+R2 | 11+R5 / 6+R3 |
| J12 | 12+R4 / 0 | 10+R4 / 1+R2 | 11+R3 / 3+R2 |
| J13 | 15+R6 / 1 | 16+R5 / 5+R2 | 18+R4 / 6+R3 |
| K15 | 14+R5 / 0 | 18+R3 / 4+R2 | 17+R3 / 8+R2 |

**Gegner im Untergrund**

| Sektor | leicht | mittel | schwer |
|---|---|---|---|
| I13-1, J13-1, J14-1, K14-1 | 0 / 0 | 0 / 0 | 0 / 0 |
| K15-1 | 14+R6 / 0 | 14+R4 / 4+R3 | 15+R4 / 6+R4 |
| K15-2 | 10+R3 / 0 | 15+R2 / 5+R2 | 12+R3 / 10+R2 |
| L15-2 | 12+R2 / 1+R2 | 17+R2 / 5+R2 | 10+R3 / 14+R2 |
| L15-3 | 26 / 2 | 20 / 8 | 13 / 15 |

**Blutkatzen:** nur I10, Anzahl 3 / 4 / 5, 5 Plätze.

**Reihenfolge der Kampagne und Fortschritt** (PATCH057; es zählt der hinterste Sektor dieser Liste, den der Spieler besitzt)

H7 44, H8 45, H9 55, I9 60, H10 58, I10 63, I11 65, J11 70, I12 68, J12 70, I13 70, J13 75, I13-1 72, J13-1 75, J14-1 80, K14-1 82, K15 90, K15-1 85, K15-2 95, L15-2 98, L15-3 100, sonst 50. H11 zählt nicht mit.

## Bekannte Grenzen nach Etappe 2a

Sie kommen in `docs/unfinished-business/progress.md` und werden hier **nicht** behoben:
- Keine Gegenangriffe, auch nicht der erste auf H7 (2b). Gegnerstärke noch nach JA2-Regeln (2b).
- Tunnel und Komplex sind von J13 aus zu Fuß noch nicht erreichbar, das Kraftwerk gehört zu Etappe 3. Die Selbsttests setzen den Trupp dort ab.
- Enricos UB-E-Mail, der AIM-Rabatt, M.E.R.C. ab dem ersten Tag und UB-Händler folgen in Etappe 4 und 5.
- `QUEST_DESTROY_MISSLES` gehört zu Etappe 3. Bis dahin ist die Questliste leer.

---

### Task 1: Schalter in `game.json`

**Files:**
- Modify: `src/externalized/policy/GamePolicy.h`, `DefaultGamePolicy.cc`, `assets/externalized/game.json`, `rust/stracciatella/src/schemas/yaml/game.schema.yaml`, `assets/mods/unfinished-business/data/game.patch.json`
- Test: `src/externalized/policy/DefaultGamePolicy_unittest.cc` (neu, in das dortige CMake eintragen)

**Interfaces:**
- Produces: `bool`-Felder an `GamePolicy`, gelesen aus dem neuen Objekt `campaign.features`, alle mit Standard `true`:

| JSON-Schlüssel | Feld | schaltet ab (falls `false`) |
|---|---|---|
| `queen_ai` | `campaign_queen_ai` | Strategie-KI der Königin, Garnisonen, Patrouillen |
| `meanwhiles` | `campaign_meanwhiles` | Zwischensequenzen |
| `arulco_events` | `campaign_arulco_events` | Arulco-Quests, tägliche NPC-Ereignisse, Enricos E-Mails, Mike, Iggy, Madlab |
| `terrorists` | `campaign_terrorists` | Terroristen, Carmen, Attentäter |
| `creatures` | `campaign_creatures` | Kreaturen |
| `bloodcat_ambushes` | `campaign_bloodcat_ambushes` | Überfälle beim Reisen |
| `prisoners` | `campaign_prisoners` | Angebot zur Aufgabe, Gefangennahme |
| `mine_income` | `campaign_mine_income` | Minen, Vorarbeiter, Einkommen |
| `town_loyalty` | `campaign_town_loyalty` | Loyalität |
| `militia` | `campaign_militia` | Milizausbildung |
| `bobby_ray` | `campaign_bobby_ray` | Bobby Ray |
| `insurance` | `campaign_insurance` | Versicherung |
| `medical_deposits` | `campaign_medical_deposits` | medizinische Kaution |
| `equipment_shipment` | `campaign_equipment_shipment` | Nachsenden der Ausrüstung scheidender Söldner |
| `helicopter` | `campaign_helicopter` | Skyrider und Flughafen |

- [x] **Step 1: Failing Unit-Tests**

```cpp
TEST(DefaultGamePolicy, campaignFeaturesAreOnByDefault)   // JSON ohne "features": alle 15 Felder true
TEST(DefaultGamePolicy, campaignFeaturesCanBeSwitchedOff) // {"campaign":{"features":{"queen_ai":false}}}: nur campaign_queen_ai false
```

- [x] **Step 2: Fehlschlag prüfen, Felder, Schema und kommentierte Einträge in `game.json` ergänzen, Tests grün.**
- [x] **Step 3:** In der Mod alle 15 Schalter auf `false` setzen. In diesem Task fragt noch kein Spielcode die Schalter ab.
- [x] **Step 4:** `cargo test --workspace`, alle Unit-Tests, `newgame` mit und ohne UB → PASS.
- [x] **Step 5: Commit** `Add switches for the campaign features of Arulco`.

### Task 2: Weltdaten in der Mod

**Files:**
- Create in `assets/mods/unfinished-business/data/`: `strategic-map-movement-costs.json`, `strategic-map-sam-sites-air-control.json`, `strategic-map-towns.json`, `strategic-map-underground-sectors.json`, `strategic-map-sectors-descriptions.json`, `strategic-bloodcat-placements.json`, `strategic-bloodcat-spawns.json`, `strategic-map-cache-sectors.json`, `strategic-map-creature-lairs.json`, `army-garrison-groups.json`, `army-patrol-groups.json`, `loading-screens-mapping.json`, sowie Patches für `strategic-mines`, `strategic-map-npc-placements`, `loading-screens`, `strings/strategic-map-town-names-*`, `strings/strategic-map-town-name-locatives-*` und `strings/strategic-map-land-types-*`
- Modify: `src/externalized/strategic/UndergroundSectorModel.cc` nur falls nötig, `src/game/Strategic/Map_Screen_Interface_Map.cc` (Städtenamen)
- Test: `src/game/UnfinishedBusiness/UB_World_unittest.cc`, Selbsttest `world` in `src/game/SelfTest.cc`

**Interfaces:**
- Consumes: JSON-Formate aus `assets/externalized/`.
- Produces: gültige Weltdaten für alle folgenden Tasks; `SelfTest` `world`.

**Entscheidungen**
- Städte: Alle 12 Einträge mit ihren Nummern und `internalName` bleiben, denn Minen, Profile und Felder im Spielstand hängen daran. Alle bekommen `"sectors": []`, außer zweien, die UB neu benutzt: Nummer 8 (`ESTONI`) wird „Varrez“ mit H11, I10, I11 und `townPoint` {100, 80}; Nummer 10 (`BALIME`) wird „Abandoned Mine“ mit I13. Miliz ist überall verboten. Auf der Karte erscheint nur ein Stadtname, der mindestens einen Sektor hat, und für I13 keiner.
- Minen: Es bleiben sechs Einträge. `H8`/`H9` und `J14` werden durch Sektoren außerhalb der UB-Welt ersetzt (`G8`/`G9`, `I14`).
- Untergrund: die acht UB-Ebenen mit den Zahlen oben, dazu leer die Einträge, die der Lader verlangt (E13-1, H9-1, H4-2).
- SAM: Luftraumtabelle nur Nullen. Die vier Stellungen bleiben.
- NPC-Plätze: kein NPC und keine alternative Karte in einem UB-Sektor. Einträge bleiben erhalten, weil der Code sie ohne Prüfung benutzt.
- Ladebildschirme: neue Bilder ans Ende der Liste, Zuordnung nach `GetLoadScreenID` in `Loading Screen.c` von UB. H7 bekommt immer `LS_HELICRASH.STI`, bis H8 besucht wurde, danach Schnee (kleine Abfrage im Modul, falls die Zuordnung das nicht ausdrücken kann). Treppenbilder folgen in Etappe 3.

- [x] **Step 1: Failing Selbsttest `world`** (neues Spiel, ohne zu landen). Mit UB:
  - Für alle 256 Sektoren ist „durch“ genau bei den 14 Sektoren H7–H11, I9–I13, J11–J13, K15 passierbar.
  - Jede Kante der Tabelle oben stimmt in beide Richtungen mit „passierbar/gesperrt“ überein. Von H7 aus erreicht eine Breitensuche genau die 13 Sektoren ohne K15.
  - Alle acht UB-Ebenen liefert `FindUnderGroundSector`, jede mit Truppen im erlaubten Bereich.
  - `GetTownIdForSector`: H11, I10, I11 → 8; I13 → 10; H8, J13 → 0.
  - Kein Eintrag in `GCM->getMines()` nennt einen UB-Sektor; jeder Sektor der Luftraumtabelle ist frei; `GCM->getGarrisonGroups()`, `getPatrolGroups()` und die Verstecke sind leer.

  Ohne UB: H8 gehört zu Cambria, A9 ist passierbar, Garnisonen sind vorhanden.
- [x] **Step 2: Fehlschlag mit UB prüfen, ohne UB muss der Test schon bestehen. Daten anlegen, grün.**
- [x] **Step 3:** Ladebildschirme: Im Test für jeden der 23 Sektoren Tag und Nacht prüfen, dass ein Bild zugeordnet ist und die Datei im VFS existiert.
- [x] **Step 4:** Alle Selbsttests aus Etappe 1 → PASS.
- [x] **Step 5: Commit** `Describe the world of Unfinished Business`.

### Task 3: Gegner und Fortschritt

**Files:**
- Create: `src/game/UnfinishedBusiness/UB_Campaign.{h,cc}`, `UB_Campaign_unittest.cc`
- Modify: `src/game/Strategic/Campaign_Init.cc` (`InitNewCampaign`), `Strategic_AI.cc`, `Player_Command.cc` (`SetThisSectorAsPlayerControlled`, `SetThisSectorAsEnemyControlled`), `PreBattle_Interface.cc`, `src/game/Tactical/Campaign.cc`, `src/game/Tactical/Soldier_Create.cc`, `UB_GameStart.cc`, `SelfTest.cc`

**Interfaces:**
- Consumes: `campaign_queen_ai`, `campaign_mine_income` (Task 1), Weltdaten (Task 2).
- Produces, Namespace `UB`:
  - `struct EnemyRange { UINT8 base; UINT8 random; };`
  - `struct SectorEnemies { SGPSector sector; std::array<EnemyRange, 3> admins, troops, elites; };` (Index = Schwierigkeit − 1)
  - `std::span<SectorEnemies const> SurfaceEnemies();`
  - `void InitSurfaceEnemies();`
  - `std::span<SGPSector const> CampaignOrder();` — die 21 Sektoren der Fortschrittsliste
  - `UINT8 ProgressFor(std::vector<SGPSector> const& owned);`
  - `void SetSectorOwned(SGPSector const&, bool);` / `std::vector<SGPSector> OwnedSectors();` — in `g_gameStates` unter `ub.owned_sectors`
  - `UINT8 CampaignProgress();`

- [x] **Step 1: Failing Unit-Tests:** die Tabelle der Oberfläche vollständig (alle 14 Sektoren, drei Schwierigkeiten), und

```cpp
EXPECT_EQ(UB::ProgressFor({}), 50);
EXPECT_EQ(UB::ProgressFor({H7}), 44);
EXPECT_EQ(UB::ProgressFor({H7, H8, I9, H10}), 58); // H10 steht in der Liste hinter I9
EXPECT_EQ(UB::ProgressFor({H7, H11}), 44);
EXPECT_EQ(UB::ProgressFor({H7, L15_3}), 100);
```

- [x] **Step 2: Implementieren, grün.**
- [x] **Step 3: Failing Selbsttest:** `world` prüft zusätzlich nach `InitNewGame()` auf allen drei Schwierigkeiten die Gegnerzahlen jedes Sektors gegen die Tabelle. `newgame` prüft Fortschritt 44 nach der Landung. Neuer Test `takesector`: Trupp nach H8 setzen, Gegner entfernen, Sektor über den normalen Weg einnehmen → Besitz H8, Fortschritt 45; nach Speichern und Laden unverändert.
- [x] **Step 4: Einbau.**
  - `campaign_queen_ai == false`: `InitStrategicAI` legt weder Garnisonen noch Patrouillen noch Ereignisse an, setzt aber überall `ubGarrisonID = NO_GARRISON` und `gubSAIVersion`. `StrategicHandleQueenLosingControlOfSector`, `StrategicAILookForAdjacentGroups`, `ExecuteStrategicAIAction` und `StrategicHandleMineThatRanOut` kehren sofort zurück.
  - UB aktiv: danach `UB::InitSurfaceEnemies()`. `CurrentPlayerProgressPercentage()` liefert `UB::CampaignProgress()`. Betreten eines Feindsektors ist immer `ENTERING_ENEMY_SECTOR_CODE`, nie ein zufälliger Hinterhalt.
  - `campaign_mine_income == false`: kein Abzug von 5 bei der Gegnerstärke wegen fehlenden Einkommens.
- [x] **Step 5: Grün:** Unit-Tests, `world`, `newgame`, `takesector`, `firstbattle`, `saveload` mit UB; alle Gegenproben ohne UB.
- [x] **Step 6: Commit** `Place the enemies of Unfinished Business and measure its progress`.

### Task 4: Arulco-Ereignisse abschalten

**Files:**
- Modify: `src/game/Strategic/StrategicMap.cc` (`SetupNewStrategicGame`, `HandleQuestCodeOnSectorEntry`), `Game_Event_Hook.cc`, `Strategic_Event_Handler.cc`, `Hourly_Update.cc`, `Quests.cc`, `Meanwhile.cc`, `Creature_Spreading.cc`, `Strategic_Movement.cc` (`TestForBloodcatAmbush`), `Game_Init.cc`, `src/game/Tactical/Campaign.cc`, `Soldier_Profile.cc`, `Overhead.cc`, `Merc_Hiring.cc` (Enricos Brief), `src/game/TacticalAI/DecideAction.cc`, `src/game/Strategic/Auto_Resolve.cc`, `Map_Screen_Interface.cc`, `SelfTest.cc`

**Interfaces:**
- Consumes: Schalter `meanwhiles`, `arulco_events`, `terrorists`, `creatures`, `bloodcat_ambushes`, `prisoners`.
- Produces: Selbsttest `quietweek`.

- [x] **Step 1: Failing Selbsttest `quietweek`** (UB, Sci-Fi an): landen, acht Spieltage ohne Eingabe vergehen lassen. Danach:
  - kein Ereignis der Arten `EVENT_MEANWHILE`, `EVENT_CREATURE_*`, `EVENT_EVALUATE_QUEEN_SITUATION`, `EVENT_CHECK_ENEMY_CONTROLLED_SECTOR`, `EVENT_ENRICO_MAIL`, `EVENT_SETUP_MINE_INCOME`, `EVENT_HANDLE_MINE_INCOME`, `EVENT_HANDLE_INSURED_MERCS` in der Warteschlange und keins davon ausgelöst;
  - alle Einträge in `gubQuest` sind `QUESTNOTSTARTED`;
  - keine E-Mail von Enrico oder den Rebellen-Absendern im Postfach, auch keine alten gelesenen;
  - keine Gegnergruppe unterwegs, Gegnerzahlen in allen Sektoren wie am Anfang;
  - kein Terrorist aktiv, kein Arulco-NPC in einem UB-Sektor.

  Ohne UB: derselbe Ablauf über zwei Tage, `QUEST_DELIVER_LETTER` läuft und die täglichen Ereignisse stehen in der Warteschlange.
- [x] **Step 2: Fehlschlag mit UB prüfen, Gegenprobe ohne UB besteht.**
- [x] **Step 3: Abschalten**, jeweils an der zentralsten Stelle:
  - Tägliche Ereignisse gar nicht erst einplanen. `EVENT_DAILY_EARLY_MORNING_EVENTS` und `EVENT_DAILY_UPDATE_BOBBY_RAY_INVENTORY` bleiben, weil daran auch allgemeine Dinge und die Händler hängen, nur ihre Arulco-Teile entfallen.
  - `meanwhiles` ersetzt die Abfrage von `UB::IsActive()` in `ScheduleMeanwhileEvent`.
  - `terrorists`: `DecideActiveTerrorists` entfällt, und `Overhead.cc` teilt beim Tod nicht durch `gubNumTerrorists`.
  - `prisoners`: kein Angebot zur Aufgabe, `fDoCapture` bleibt FALSE, `AttemptPlayerCapture` liefert FALSE. `EnemyCapturesPlayerSoldier` selbst bleibt unverändert.
  - `arulco_events`: kein Quest, keine Brief- und Berichts-E-Mails von Enrico, kein Brief für den ersten Söldner, kein Mike, Iggy, Madlab, keine Berichte über Gegner in I13.
- [x] **Step 4: Grün** (`quietweek` dreimal, weil Zufall im Spiel ist), alle übrigen Selbsttests mit und ohne UB.
- [x] **Step 5: Commit** `Switch off the events of Arulco in Unfinished Business`.

### Task 5: Geld, Verträge und Landezone

**Files:**
- Modify: `src/game/Strategic/Strategic_Mines.cc`, `Strategic_Town_Loyalty.cc`, `Town_Militia.cc`, `Assignments.cc`, `Map_Screen_Interface_Border.cc`, `MapScreen.cc`, `Merc_Contract.cc`, `Player_Command.cc`, `Map_Screen_Helicopter.cc`, `src/game/Laptop/Laptop.cc`, `AIM.cc`, `AIMLinks.cc`, `AIMMembers.cc`, `src/game/Tactical/Soldier_Profile.cc`, `Merc_Hiring.cc`, `SelfTest.cc`

**Interfaces:**
- Consumes: Schalter `mine_income`, `town_loyalty`, `militia`, `bobby_ray`, `insurance`, `medical_deposits`, `equipment_shipment`, `helicopter`.
- Produces: `bool UB::CanArriveIn(SGPSector const&)` in `UB_Campaign.h`: passierbar und im Besitz des Spielers.

- [x] **Step 1: Failing Selbsttest `economy`** mit UB:
  - Einnehmen von H8 und I11 startet keine Loyalität, keinen Bericht über eine Befreiung, keine Mine und platziert keine Minenarbeiter.
  - `MilitiaTrainingAllowedInSector` ist für alle UB-Sektoren false, der Milizknopf auf der Karte ist abgeschaltet.
  - `GoToWebPage` für Bobby Ray und Versicherung führt auf keine benutzbare Seite.
  - Für alle AIM-Profile ist `bMedicalDeposit` aus. Anheuern kostet genau Vertrag plus Ausrüstung.
  - Ein scheidender Söldner in H8 lässt seine Ausrüstung in H8, ohne Frage nach einem Ort.
  - Landezone: H7 (besetzt vom Spieler) erlaubt, H9 (Feind) und A9 (gesperrt) abgelehnt, auch beim automatischen Umlenken.

  Ohne UB: Kaution ist an, Milizausbildung in Drassen erlaubt, die Frage nach dem Ort der Ausrüstung kommt.
- [x] **Step 2: Fehlschlag prüfen, umsetzen, grün.** Webseiten verschwinden aus Lesezeichen und AIM-Verweisen oder zeigen die vorhandene Seite „nicht erreichbar“, wie in UB. Die Minen werden beim Spielstart als leer geführt, ohne die Auswahlschleifen in `InitializeMines` auszuführen.
- [x] **Step 3: Review Focus 5:** `UB::STATE_VERSION` wird 2. `GetLoadRefusal` lehnt UB-Spielstände mit älterer Version ab, bevor das laufende Spiel angetastet wird: `This game was saved with an older version of Unfinished Business and cannot be loaded anymore.` Ist die Version vor dem eigentlichen Laden nicht lesbar, dient die Versionsnummer der Mod im Manifest (`0.2.0`) dazu. Unit-Test und Selbsttest mit einem selbst erzeugten alten Spielstand.
- [x] **Step 4: Commit** `Switch off income, militia and the Arulco web sites in Unfinished Business`.

### Task 6: Karte und Radar

**Files:**
- Modify: `src/game/Strategic/Map_Screen_Interface_Map.cc`, `src/game/TileEngine/Radar_Screen.cc`, `src/game/TileEngine/WorldDef.cc`
- Test: Selbsttest `world`

**Interfaces:**
- Consumes: Weltdaten (Task 2), Gegner (Task 3).
- Produces: –

- [x] **Step 1: Failing Test:** Ein Sektor, den UB sperrt, lässt sich auf der Karte nicht auswählen und nicht als Ziel setzen; die 14 passierbaren schon. Für J14, K14 und L15 gilt das nur in ihrer Untergrundebene.
- [x] **Step 2:** `SectorIsPassable`/Auswahl aus den Bewegungskosten ableiten statt aus einer festen Liste, sofern die Liste noch fest ist.
- [x] **Step 3:** PATCH164: Untergrundebenen der Karte zeigen entdeckte Gegner wie die Oberfläche. Nur mit UB, weil JA2 unverändert bleibt.
- [x] **Step 4:** PATCH118: Hat eine UB-Karte kein Radarbild im Archiv (K16), wird das Radarbild aus der Karte verkleinert erzeugt oder, falls die Karte keins enthält, ein leeres Bild gezeigt. Nie das Bild aus Arulco. Was die Originaldatei enthält, zuerst prüfen und im Bericht festhalten.
- [x] **Step 5: Grün, Commit** `Show the map of Unfinished Business`.

### Task 7: Alle Sektoren betreten, Abnahme

**Files:**
- Modify: `src/game/SelfTest.cc`, `docs/unfinished-business/progress.md`, `docs/unfinished-business/README.md`

- [x] **Step 1: Selbsttest `sectors`:** Trupp landet, dann nacheinander in jeden der 23 Sektoren (15 an der Oberfläche einschließlich K16, acht im Untergrund) setzen und ihn in der taktischen Ansicht über den normalen Weg betreten. Je Sektor: geladen, Trupp im Sektor, 50 Frames ohne Fehler, Zahl der Gegner im Sektor gleich der strategischen Zahl (höchstens `MAX_STRATEGIC_TEAM_SIZE`). Auf leicht und schwer. (Umgesetzt als zwei Selbsttests: `sectors` und `sectors-hard`.)
- [x] **Step 2:** Gefundene Fehler beheben, jeweils eigener Commit.
- [x] **Step 3: Marsch:** Der Trupp geht über den normalen Reisebefehl von H7 über H8, H9, I9, I10, I11, I12, J12 nach J13. Gegner werden vor jedem Schritt entfernt. Er kommt überall an.
- [x] **Step 4:** `progress.md`: Status aller betroffenen Patches (013–016, 045, 046, 051, 055–057, 100–104, 108–113, 118, 125, 126, 128, 130, 131, 135, 164), bekannte Grenzen aus diesem Plan. `README.md`: Stand, Sichtprüfung, neue Selbsttests. Beispielpfade wie `/pfad/zu/JA2`.
- [x] **Step 5: Gesamtabnahme:** voller Build ohne neue Warnungen, `cargo test --workspace`, Unit-Tests, alle Selbsttests mit und ohne UB, ein vorhandener JA2-Spielstand lädt.
- [x] **Step 6: Commit** `Document the world of Unfinished Business`.
