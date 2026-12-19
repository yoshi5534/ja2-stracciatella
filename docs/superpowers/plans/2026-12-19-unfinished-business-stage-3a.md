# Unfinished Business, Etappe 3a (Kraftwerk und Ventilator) – Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Die Hauptquest „Raketen zerstören“ läuft von Spielbeginn an, und der Trupp kommt vom Kraftwerk J13 durch den Ventilator in den Tunnel J14-1, wie in UB: Ventilator im Kampf anhalten oder sprengen.

**Architecture:** Zustand der Hauptquest in `g_gameStates` (`ub.quest.*`), Logik als neuer Teil des Moduls `src/game/UnfinishedBusiness/` (`UB_MainQuest`), wenige Aufrufe aus dem Spiel (Tod, Rundenende, Kampfende, Explosion, Sektor laden und verlassen). Ein Werkzeug im Selbsttest liest vorher die Kartendaten aus, die für die ganze Etappe 3 gebraucht werden.

**Tech Stack:** C++20, GoogleTest, Selbsttests

**Spec:** `docs/superpowers/specs/2026-12-13-unfinished-business-design.md` (Etappe 3)

**Etappe 3 im Überblick** (je ein eigener Plan, in dieser Reihenfolge):
- **3a** Kraftwerk und Ventilator (dieser Plan)
- **3b** Tunnel, Komplex, Angriffe im Untergrund (die vier Voraussetzungen aus 2b in `docs/unfinished-business/naechste-schritte.md`)
- **3c** Raketenschalter und Ende (Morris' Notiz, Gegenstand 336, Profil 75 = Deidranna im Fork)
- **3d** Videos (Bink → MPEG-1 mit ffmpeg, Wiedergabe mit `pl_mpeg`)

**Vorlage:** Original-UB-Quelltext, vor allem `Tactical/Ja25_Tactical.c`, `TileEngine/Explosion Control.c`, `Strategic/strategicmap.c`, `Strategic/Ja25 Strategic Ai.c`, `Strategic/Quests.c`, `Tactical/TeamTurns.c`, `Tactical/Overhead.c`, `Strategic/Strategic Exit GUI.c`.

## Global Constraints

- Branch `feature/unfinished-business`. Nicht pushen ohne Rückfrage, kein Upstream-PR. `ios-port` wird **nicht** gemergt.
- Commits als `yoshi5534 <yoshi5534@users.noreply.github.com>`. Keine Originaldateien aus JA2 oder UB, keine persönlichen Pfade in Commits und Dokumenten.
- Ohne aktive UB-Mod bleibt JA2 unverändert, auch beim Laden alter Spielstände. Das Dateiformat der Spielstände bleibt unverändert.
- UB wird nur über `UB::IsActive()` oder `UB::IsEnabledIn()` abgefragt.
- Zustand im Spielstand liegt in `g_gameStates` mit dem Präfix `ub.`. `UB::STATE_VERSION` wird 4, die Mod-Version `0.4.0`.
- Zahlen kommen 1:1 aus dem UB-Code, außer wo dieser Plan eine Entscheidung nennt.
- Vor dem Commit die geänderten Dateien mit `-Werror=narrowing` übersetzen (der iOS-Build nutzt clang).
- Code-Stil der Nachbardateien: Tabs, keine Umformatierungen. Vor Cargo und CMake: `export PATH=$HOME/.cargo/bin:$PATH`.

## Entscheidungen gegenüber dem Original

1. **Keine Söldner-Zitate, keine Textfenster, kein Alarmton, keine Ventilatorgeräusche** in 3a. Zitate gehören zu Etappe 5; mit JA2-Söldnern würden unpassende JA2-Sätze laufen.
2. **Fakt 423** (Biggens im Trupp und Ventilator angehalten) wird nicht gesetzt, Biggens gibt es erst in Etappe 4.
3. **Zaun-Schock in J13** (PATCH202) wird übernommen, weil er das Kraftwerk als Hindernis erst ausmacht.
4. **Darstellung des Ventilators** (PATCH024/025/041/042/044): nur so weit, wie es zum Spielen nötig ist (angehaltener Ventilator sichtbar anders, Durchgang benutzbar). Feinheiten der Zeichenreihenfolge bleiben offen und kommen in die Fortschrittsliste.
5. **Fehler im Original** bei den Tunnelgegnern (K14-1 prüft das Kennzeichen für Tunnel 1, `strategicmap.c:5513`) wird behoben: K14-1 prüft Tunnel 2.

## Review Focus

1. Der Ventilator wird angehalten, dann endet der Kampf, dann Speichern und Laden: der Durchgang ist zu, der Ventilator läuft, Anhalten geht nicht noch einmal.
2. Der Ventilator wird gesprengt, dann Speichern, Laden, J13 verlassen und wieder betreten: der Durchgang bleibt offen.
3. Der Trupp geht durch den Durchgang, während der Ventilator nach dem Zug wieder anläuft: kein Söldner bleibt im Durchgang stecken.
4. JA2 ohne UB: keine neue Quest, kein neues Kennzeichen, Explosionen und Türen wie vorher.
5. Ein Spielstand aus 2b (Version 3) wird abgelehnt.

## Die Regeln (aus dem UB-Code)

- **Quest:** `QUEST_DESTROY_MISSLES = 23` beginnt beim Spielstart (`Quests.c:1393, 1431-1433`).
- **Geld:** einmalig in H9 auf Feld 9026 (15000 / 10000 / 7000 für leicht / mittel / schwer) und in I10 auf den Feldern 11894 und 7906 (`strategicmap.c:5468-5490`; Werte in I10 aus dem Code übernehmen).
- **Ventilator:** Struktur `FIFTHOSTRUCT` auf Feld 10980 in J13.
  - **Anhalten** (`Ja25_Tactical.c:380-474, 1076-1150`): nur im Rundenkampf in J13, nur einmal je Spiel. Vier markierte Gegner nach Startfeld: 15100, 12220, 14155, 13980. Stirbt ein Gegner in J13: Ist ein zufällig gewählter markierter Platz noch belegt und dieser Gegner der Sterbende, oder leben höchstens 2 markierte, hält der Ventilator an.
  - **Angehalten:** Fakt 422 (`FACT_FAN_STOPPPED`), Grafik von Untertyp 1 auf 7, Ausgang auf Feld 10979 nach J14-1, Feld 19749. Er läuft nach 2 Zügen (schwer: 1) wieder an und auch, wenn der Kampf endet; dann ist der Ausgang wieder weg.
  - **Sprengen** (`Explosion Control.c:571-574, 3631-3704`): Sprengschaden auf eines der neun Felder 10978-10980, 10818-10820, 10658-10660. Danach ist der Ausgang dauerhaft offen, und in den Tunnel kommen Gegner (`Ja25 Strategic Ai.c:1083-1241`), außer die Söldner waren schon im Komplex.
- **Wie der Trupp durchkam** wird beim Verlassen von J13 vermerkt (`Strategic Exit GUI.c:759-764`, `strategicmap.c:5382-5421`).
- **Lärm am Tunnel:** Sprengung des Ventilators setzt das Kennzeichen „Lärm am Tunneltor“ (`Ja25_Tactical.c:718-723`). Das Tor selbst gehört zu 3b.

## Bekannte Grenzen nach 3a

- Tunnel, Tor, Komplex, Angriffe im Untergrund: 3b. Raketenschalter und Ende: 3c. Videos: 3d.
- Ohne Zitate und Textfenster bekommt der Spieler keinen Hinweis, dass der Ventilator anhält oder gesprengt werden kann.

---

### Task 1: Kartendaten erkunden

**Files:**
- Create: `src/game/SelfTest_MapSurvey.{h,cc}`, `docs/unfinished-business/kartendaten.md`

**Interfaces:**
- Produces: Selbsttest `mapsurvey`, der für J13, J13-1, J14-1, K14-1, K15, K15-1, K15-2, L15-2, L15-3 je Karte ausgibt: alle Ausgänge (Feld → Zielsektor, Zielfeld), Türen mit Schloss und Schlüsselnummer, Gegenstände mit Aktion (Feld, Aktion, Frequenz), Schalter, Strukturen vom Typ `FIFTHOSTRUCT` mit Untertyp, Platzierungen mit Profil (Feld, Profil, Team) und die Gegenstände in deren Ausrüstung, Gegenstände auf dem Boden mit Nummern über dem, was `items.json` kennt.

- [ ] **Step 1:** Selbsttest schreiben, der jede Karte mit `LoadWorld` lädt und die Liste ausgibt (nur lesen, nichts prüfen außer: Karte lädt). Gegenstände, die der Lader heute verwirft (`World_Items.cc`), vor dem Verwerfen mitschreiben.
- [ ] **Step 2:** Laufen lassen und die Ergebnisse in `docs/unfinished-business/kartendaten.md` festhalten. Darin müssen die offenen Fragen beantwortet sein: Ausgänge K14-1 → K15-1 und zwischen den Ebenen des Komplexes; wo der Schalter der verstärkten Tür (Aktion 28) liegt; Feld und Frequenz der Aktion 29 in L15-3; ob Morris (Profil 75) in L15-3 per Profil platziert ist und ob er Gegenstand 336 trägt; was J13-1 und I13-1 zum Weg beitragen; ob der Ventilator auf 10980 als `FIFTHOSTRUCT` Untertyp 1 vorliegt. Die Datei enthält nur Zahlen und Beschreibungen, keine Kartendaten.
- [ ] **Step 3: Commit** `Survey the maps of the Unfinished Business main quest`.

### Task 2: Zustand und Quest

**Files:**
- Create: `src/game/UnfinishedBusiness/UB_MainQuest.{h,cc}`, `UB_MainQuest_unittest.cc`
- Modify: `src/game/Strategic/Quests.{h,cc}`, `src/game/Strategic/Facts.h`, `src/game/Strategic/StrategicMap.cc` (Sektor laden: Geld in H9 und I10), `UB_GameStart.h`, `assets/mods/unfinished-business/manifest.json`

**Interfaces** (Namespace `UB`):
- `enum class FanState { Running, Stopped, BlownUp };`
- `enum class FanPassage { NotYet, BlewUp, Stopped };`
- `struct MainQuestState { FanState fan; FanPassage passage; bool fan_was_stopped; INT32 turn_fan_stopped; INT32 turns; UINT32 flags; /* weitere Kennzeichen aus JA25_SAVE_INFO, soweit 3a sie braucht */ };` mit `Load…`/`Save…` über `g_gameStates` (`ub.quest.*`)
- `UINT8 TurnsFanStaysStopped(UINT8 difficulty);` — 2, schwer 1
- `bool IsFanGridNo(GridNo);` — die neun Felder
- `void StartMainQuest();`
- Konstanten: `QUEST_DESTROY_MISSLES = 23`, `FACT_FAN_STOPPPED = 422`, `FAN_GRIDNO = 10980`, `FAN_EXIT_GRIDNO = 10979`, `TUNNEL_ARRIVAL_GRIDNO = 19749`

- [ ] **Step 1: Failing Unit-Tests:** Züge je Schwierigkeit, die neun Felder (und Nachbarn nicht), Speichern und Laden des Zustands.
- [ ] **Step 2: Implementieren, grün.** Quest 23 startet beim neuen Spiel nur mit UB; JA2 bleibt bei seinen Quests.
- [ ] **Step 3: Geld in H9 und I10** beim ersten Betreten, wie im Original; Selbsttest prüft die Beträge.
- [ ] **Step 4:** `STATE_VERSION` 4, Mod-Version `0.4.0`; Selbsttests `newgame`, `saveload`, `ubsave-refused` anpassen.
- [ ] **Step 5: Commit** `Start the main quest of Unfinished Business`.

### Task 3: Ventilator anhalten

**Files:**
- Modify: `src/game/Tactical/Overhead.cc` (Tod eines Gegners, Kampfende), `src/game/Tactical/TeamTurns.cc` (Zug zählen), `src/game/Strategic/StrategicMap.cc` (J13 laden: Zustand anwenden), `UB_MainQuest.cc`
- Create: `src/game/SelfTest_PowerPlant.{h,cc}`

**Interfaces:**
- `void UB::OnSoldierDied(SOLDIERTYPE const&);`, `void UB::OnTurnEnded();`, `void UB::OnCombatEnded();`, `void UB::ApplyFanToLoadedMap();`

- [ ] **Step 1: Failing Selbsttest `fan`:** J13 im Rundenkampf laden, die markierten Gegner bis auf 2 töten → Fakt 422, Ausgang auf 10979 nach J14-1/19749, Grafik Untertyp 7. Nach 2 Zügen (schwer 1) und beim Kampfende ist der Ausgang weg; erneutes Töten hält ihn nicht mehr an. Ohne UB: kein Fakt, kein Ausgang.
- [ ] **Step 2: Umsetzen** nach `Ja25_Tactical.c:380-529, 637-650, 1076-1150, 1469-1526`. Änderungen an der Karte über `ApplyMapChangesToMapTempFile`, damit sie das Verlassen des Sektors überstehen.
- [ ] **Step 3: Review Focus 1 und 3** als Teil von `fan`.
- [ ] **Step 4: Zaun-Schock** (Entscheidung 3, PATCH202): Drahtschere am Zaun in J13 schockt statt zu schneiden; Selbsttest.
- [ ] **Step 5: Commit** `Let the fan of the power plant stop`.

### Task 4: Ventilator sprengen und Tunnelgegner

**Files:**
- Modify: `src/game/TileEngine/Explosion_Control.cc`, `src/game/Tactical/Strategic_Exit_GUI.cc` (wie der Trupp durchkam), `src/game/Strategic/StrategicMap.cc` (Tunnelgegner beim Laden an den Eingang), `UB_MainQuest.cc`, `UB_StrategicAI.cc` (Tunnelgegner)

**Interfaces:**
- `void UB::OnExplosionDamage(GridNo, INT8 level);`, `void UB::OnLeavingSector(SGPSector const& to);`, `void UB::AddTunnelEnemies();`

- [ ] **Step 1: Failing Selbsttest `fanblast`:** Sprengladung auf 10980 → dauerhafter Ausgang, Tunnelgegner in J14-1 und K14-1 mit den Zahlen des Originals je Schwierigkeit, Kennzeichen „Lärm am Tunneltor“. Speichern, laden, J13 verlassen und wieder betreten: Ausgang offen (Review Focus 2). Durch den Ausgang nach J14-1: „gesprengt“ vermerkt. Ohne UB: Explosion an der Stelle ohne Folgen außer den normalen.
- [ ] **Step 2: Umsetzen**, Gegner im Untergrund über `FindUnderGroundSector` setzen (nicht `SectorInfo`). Entscheidung 5 (Tunnel-2-Fehler) umsetzen.
- [ ] **Step 3:** Prüfen, ob der Ventilator mit gewöhnlichen Sprengmitteln überhaupt Schaden nimmt (Struktur-Daten des Tilesets). Falls nicht: wie das Original es löst, im Bericht festhalten und nachbauen.
- [ ] **Step 4: Commit** `Let the fan of the power plant be blown up`.

### Task 5: Dokumentation und Abnahme

**Files:**
- Modify: `docs/unfinished-business/progress.md`, `README.md`, `naechste-schritte.md`

- [ ] **Step 1:** `progress.md`: Status der betroffenen Patches, Entscheidungen 1 bis 5, bekannte Grenzen. `README.md`: neue Selbsttests, Sichtprüfung für J13. `naechste-schritte.md`: 3a erledigt, nächster Schritt 3b.
- [ ] **Step 2: Gesamtabnahme:** voller Build ohne neue Warnungen, `cargo test --workspace`, Unit-Tests, alle Selbsttests mit und ohne UB, ein JA2-Spielstand lädt.
- [ ] **Step 3: Commit** `Document the power plant of Unfinished Business`.
