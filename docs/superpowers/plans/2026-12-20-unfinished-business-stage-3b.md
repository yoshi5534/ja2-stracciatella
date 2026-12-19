# Unfinished Business, Etappe 3b (Tunnel, Komplex, Angriffe im Untergrund) – Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Der Trupp kommt von J14-1 durch den Tunnel und das Tor in K14-1 in den Komplex (K15-1, K15-2, L15-2) bis L15-3, wie in UB: Lärm am Tor lockt Gegner, der Schalter in K15 öffnet die befestigte Tür, und die Gegner greifen den Komplex im Untergrund an.

**Architecture:** Regeln für Tor, Tür und Komplex kommen in `UB_MainQuest` (Zustand `ub.quest.*`), die Angriffe im Untergrund in `UB_StrategicAI`. Dazu kommen kleine, mit `UB::IsActive()` oder Ebene geschützte Korrekturen in `Queen_Command.cc` und `PreBattle_Interface.cc`, damit Gegnergruppen im Untergrund überhaupt gezählt und aufgestellt werden.

**Tech Stack:** C++20, GoogleTest, Selbsttests

**Spec:** `docs/superpowers/specs/2026-12-13-unfinished-business-design.md` (Etappe 3)

**Etappe 3 im Überblick:** 3a Kraftwerk und Ventilator (fertig), **3b** (dieser Plan), 3c Raketenschalter und Ende, 3d Videos.

**Vorlage:** Original-UB-Quelltext, vor allem `Strategic/strategicmap.c` (5421-5670), `Strategic/Ja25 Strategic Ai.c` (1488-1764, 1984-2436, 2744-2757), `Strategic/Queen Command.c` (129-138, 374-388, 917), `TileEngine/Explosion Control.c` (536, 3706-3778), `Tactical/Handle Doors.c` (641-642, 1465-1481), `Strategic/PreBattle Interface.c` (2003-2041), `Tactical/PATHAI.c` (~1224-1265). Patches PATCH109, 123, 127, 166, 167, 171.

## Global Constraints

- Branch `feature/unfinished-business`. Nicht pushen ohne Rückfrage, kein Upstream-PR. `ios-port` wird **nicht** gemergt.
- Commits als `yoshi5534 <yoshi5534@users.noreply.github.com>`. Keine Originaldateien aus JA2 oder UB, keine persönlichen Pfade in Commits und Dokumenten.
- Ohne aktive UB-Mod bleibt JA2 unverändert, auch beim Laden alter Spielstände und in der Zufallsfolge. Das Dateiformat der Spielstände bleibt unverändert.
- UB wird nur über `UB::IsActive()` oder `UB::IsEnabledIn()` abgefragt. Korrekturen an JA2-Code, die nur im Untergrund mit Gegnergruppen greifen (JA2 hat dort nie Gruppen), dürfen ohne Schalter bleiben, wenn ein Selbsttest ohne UB das unveränderte Verhalten zeigt.
- Zustand im Spielstand liegt in `g_gameStates` mit dem Präfix `ub.`. `UB::STATE_VERSION` wird 5, die Mod-Version `0.5.0`.
- Zahlen kommen 1:1 aus dem UB-Code, außer wo dieser Plan eine Entscheidung nennt.
- Vor dem Commit die geänderten Dateien mit `-Werror=narrowing` übersetzen (der iOS-Build nutzt clang).
- Code-Stil der Nachbardateien: Tabs, keine Umformatierungen. Vor Cargo und CMake: `export PATH=$HOME/.cargo/bin:$PATH`.

## Entscheidungen gegenüber dem Original

1. **Angreifer im Untergrund erscheinen**, auch wenn Söldner im Zielsektor sind. Im Original verhindert das ein Fehler (`Queen Command.c:917` nimmt Gruppen nur an der Oberfläche); umgesetzt wird, was gemeint war.
2. **Ablauf wie im Original:** Gruppe direkt im Zielsektor, sofort die Kampfvorschau (`InitPreBattleInterface(group, TRUE)`), kein Unterwegs-Ereignis. Nicht während eines Sektorwechsels (`gfTacticalTraversal`); dann beim nächsten Prüfen.
3. **Angriffsfeld nicht begehbar:** nächstes freies Feld darum (wie Etappe 2b, Entscheidung 2), nie eine Ausnahme.
4. **Gegner beim Betreten von K15-1:** Fehler im Original behoben: jeder Gegner wird höchstens einmal versetzt, die Schleife endet, wenn keiner mehr übrig ist. Wie im Original bei jedem Betreten (nicht nur aus K14-1), einmal je Spiel.
5. **Tor-Sperre ohne Zitat:** Der einmalige Abbruch des ersten Tretens, Hebelns oder Sprengens am Tor entfällt bis Etappe 5; er dient nur dem Hinweis-Zitat.
6. **Keine Zitate** (Tor, Tür sehen, Schalter, K15 geräumt, J14-1). Aktion 27 und die Kennzeichen 0x08, 0x10, 0x8000 entfallen; 25, 26, 29 werden als Werte angelegt und tun bis 3c/4 nichts (keine Warnung „invalid action“).
7. **„Je befreit“** wird als Zustand gespeichert (`ub.liberated`) und ersetzt in `HaveMercsBeenInComplex` die Abfrage „gehört jetzt dem Spieler“. Das Entfernen der Detail-Platzierungen in zurückeroberten Sektoren (`Ja25 Strategic Ai.c:2609-2622`) bleibt offen und kommt in die Fortschrittsliste.
8. **PATCH109 ganz:** kein Rückzug und keine automatische Berechnung im Untergrund und in K15, kein Rückzug in H7.
9. **PATCH171 ganz:** auch die Türen in I10.
10. **Biggens (25, 26), Morris, Schaltpult L15-3 und Entlassungssperre ab x ≥ 14:** Etappe 3c/4.

## Review Focus

1. Angriff auf K15-1, während Söldner dort stehen und ein anderer Sektor geladen ist: Kampfvorschau, „Zum Sektor“ lädt K15-1, die Angreifer stehen am Angriffsfeld und suchen die Söldner.
2. Angriff im Untergrund, dann Speichern und Laden vor dem Kampf: Gruppe, Zählung und Kampfvorschau stimmen, keine Phantomgruppe nach dem Kampf.
3. Angriff auf einen leeren Sektor im Untergrund: Die Zahlen an der Oberfläche (K15, L15) bleiben unverändert.
4. JA2 ohne UB: Kampfvorschau, Rückzug, automatische Berechnung, Türen und Wegsuche wie vorher.
5. Gegner versetzen in K15-1 mit weniger als drei Gegnern: kein Hängen.

---

### Task 1: Kartendaten und Aktionswerte

**Files:**
- Modify: `src/game/SelfTest_MapSurvey.cc`, `docs/unfinished-business/kartendaten.md`, `src/game/Tactical/Action_Items.h`, `src/game/TileEngine/Explosion_Control.cc` (`PerformItemAction`)

**Interfaces:**
- Produces: Aktionswerte `ACTION_ITEM_BIGGENS_BOMBS = 25`, `ACTION_ITEM_BIGGENS_WARNING = 26`, `ACTION_ITEM_SEE_FORTIFIED_DOOR = 27`, `ACTION_ITEM_OPEN_FORTIFED_DOOR = 28`, `ACTION_ITEM_SEE_POWER_GEN_FAN = 29`; Antworten in `kartendaten.md`.

- [ ] **Step 1:** `mapsurvey` erweitern und Antworten in `kartendaten.md` eintragen: Struktur von 11418/11419 in K15-1 (Tür? lässt sie sich von Hand öffnen?), Türen 13378/13379 in K15, Begehbarkeit von 11443, 11739 (K15-1), 19312 (K15-2), 17522 (L15-2), 15705, 15712, 15233, 15706, 15713, 15234 (K15-1), Gegner-Platzierungen auf 13959, 13983, 12543 in K15-1, Kartenmitte von K15-2 und L15-2, Ausgänge zwischen den Ebenen.
- [ ] **Step 2:** Unit-Test: die fünf Werte sind 25 bis 29. Werte anlegen; in `PerformItemAction` 25, 26, 27, 29 als bewusst leere Fälle (nur mit UB erreichbar), 28 ruft `UB::OnFortifiedDoorSwitch()` aus Task 2 (bis dahin leerer Fall).
- [ ] **Step 3: Commit** `Survey the complex of Unfinished Business`.

### Task 2: Tor, befestigte Tür, Wegsuche

**Files:**
- Modify: `UB_MainQuest.{h,cc}`, `src/game/TileEngine/Explosion_Control.cc`, `src/game/Tactical/Handle_Doors.cc`, `src/game/Strategic/StrategicMap.cc` (K15-1 laden), `src/game/Tactical/PathAI.cc`
- Create/Modify: `src/game/SelfTest_Complex.{h,cc}`

**Interfaces:**
- Consumes: `MainQuestState`, Kennzeichen `MQF_NOISE_AT_TUNNEL_GATE` (3a).
- Produces: `void UB::OnStructureExplosion(GridNo)`, `void UB::OnDoorForced(GridNo)`, `void UB::OnFortifiedDoorSwitch()`, `void UB::ApplyFortifiedDoor()`, Zustand `fortified_door_open` in `MainQuestState`; Konstanten `TUNNEL_GATE_GRIDNO = 4742`, `FORTIFIED_DOOR_GRIDNO = 11419`.

- [ ] **Step 1: Failing Selbsttest `gate`:** K14-1 laden, Tor 4742 treten (Erfolg oder nicht) → Lärm-Kennzeichen; neues Spiel, Dietrich und Brecheisen am Tor → kein Kennzeichen; Explosion mit Strukturschaden in J14-1 und in K14-1 → Kennzeichen; dieselbe Explosion in J13 (außerhalb des Ventilators) → keines. Ohne UB: nie ein `ub.`-Schlüssel.
- [ ] **Step 2: Umsetzen** nach `Explosion Control.c:536, 3706-3717` und `Handle Doors.c:641-642, 1465-1481` (Entscheidung 5: kein Abbruch).
- [ ] **Step 3: Failing Selbsttest `fortifieddoor`:** In K15 Aktion 28 auslösen (Schalter 12439 oder `PerformItemAction`) → Zustand offen; K15-1 betreten → 11419 offen; vorher geschlossen; Speichern und Laden dazwischen hält den Zustand. Gegner-Wegsuche durch 11418/11419 und 13378/13379 (und I10 6820, 6020, 6660, 5860) bei geschlossener Tür: kein Weg durch die Tür; ohne UB unverändert.
- [ ] **Step 4: Umsetzen** nach `strategicmap.c:5663-5670`, `Explosion Control.c:3759-3778`, `PATHAI.c` (PATCH171). Tür nur beim Betreten (nicht beim Laden eines Spielstands, der Zustand steht in der Temp-Datei).
- [ ] **Step 5: Commit** `Make noise at the tunnel gate and open the fortified door`.

### Task 3: Komplex betreten, „je befreit“

**Files:**
- Modify: `UB_MainQuest.{h,cc}`, `UB_StrategicAI.cc` (`HaveMercsBeenInComplex`), `UB_Campaign.cc` (`SetSectorOwned`), `src/game/Strategic/StrategicMap.cc`, `SelfTest_Complex.cc`, `UB_GameStart.h`, `assets/mods/unfinished-business/manifest.json`

**Interfaces:**
- Produces: `void UB::MoveComplexEnemiesNearArrival()`, Kennzeichen `MQF_MOVED_ENEMIES_IN_COMPLEX = 0x20`, `bool UB::WasSectorLiberated(SGPSector const&)`, Zustand `ub.liberated` (Liste der Sektoren mit Ebene).

- [ ] **Step 1: Failing Selbsttest `complex`:** Mit Lärm-Kennzeichen K15-1 aus K14-1 betreten → Gegner von 13959, 13983, 12543 stehen auf 15705, 15712, 15233, bis zu drei weitere auf 15706, 15713, 15234 (je einer); zweites Betreten → keine Bewegung; ohne Lärm → keine Bewegung; mit nur zwei Gegnern in K15-1 → endet (Review Focus 5). Speichern und Laden hält das Kennzeichen.
- [ ] **Step 2: Umsetzen** nach `strategicmap.c:5575-5661` mit Entscheidung 4.
- [ ] **Step 3: Failing Unit-Test und Selbsttest:** K15-1 befreien, dann geht der Sektor an die Gegner → `WasSectorLiberated` bleibt wahr, Tunnelgegner nach Sprengung kommen nicht. Speichern und Laden hält die Liste.
- [ ] **Step 4: Umsetzen** nach `Ja25 Strategic Ai.c:1716-1764, 2744-2757` (gesetzt, wenn der Spieler den Sektor ohne Gegner übernimmt; nie gelöscht).
- [ ] **Step 5:** `STATE_VERSION` 5, Mod-Version `0.5.0`; `newgame`, `saveload`, `ubsave-refused` anpassen.
- [ ] **Step 6: Commit** `Move the enemies of the complex and remember liberated sectors`.

### Task 4: Gegnergruppen im Untergrund (Kampfvorschau, Aufstellung)

**Files:**
- Modify: `src/game/Strategic/Queen_Command.cc`, `src/game/Strategic/PreBattle_Interface.cc`, `src/game/Strategic/Auto_Resolve.cc` (falls nötig)
- Create: `src/game/SelfTest_Underground.{h,cc}`

**Interfaces:**
- Consumes: `UB::AttackGridNo()` (2b).
- Produces: Gruppen im Untergrund werden gezählt (`NumEnemiesInAnySector`), aufgestellt (`AddPossiblePendingEnemiesToBattle`, `HandleArrivalOfReinforcements` nach `PrepareEnemyForUndergroundBattle`) und am Angriffsfeld oder dem nächsten freien Feld platziert.

- [ ] **Step 1: Failing Selbsttest `undergroundgroup`:** Ohne Strategie-KI eine Gegnergruppe direkt in K15-1 anlegen, während Söldner dort sind (Gruppe mit `ubSector` = K15-1 inkl. Ebene, Angriffsfeld 11739). Kampfvorschau: kein Rückzug, keine automatische Berechnung. Betreten → Gegner der Gruppe stehen nahe 11739 und suchen; alle töten → Sektor gehört dem Spieler, keine Gruppe mehr in K15-1. Nicht begehbares Angriffsfeld → nächstes freies Feld, keine Ausnahme.
- [ ] **Step 2: Umsetzen:** die vier Stolperfallen aus `naechste-schritte.md` (`Queen_Command.cc` Randfeld-Ausnahme ~1029, fehlendes `HandleArrivalOfReinforcements` ~313-320) und die drei weiteren (Ebenenfilter ~934, Zählung ~94-102, PATCH109 in der Kampfvorschau nach `PreBattle Interface.c:2003-2041`, Entscheidung 8).
- [ ] **Step 3: Selbsttest ohne UB:** JA2-Kampfvorschau an der Oberfläche bietet Rückzug und automatische Berechnung wie vorher; Untergrund-Kampf in JA2 (Minen) unverändert (Review Focus 4).
- [ ] **Step 4: Commit** `Let enemy groups fight underground`.

### Task 5: Angriffe der Strategie-KI im Untergrund

**Files:**
- Modify: `UB_StrategicAI.{h,cc}`, `UB_StrategicAI_unittest.cc`, `src/game/SelfTest_Attacks.cc` oder neu `SelfTest_UndergroundAttacks.{h,cc}`

**Interfaces:**
- Consumes: Task 4 (Gruppen im Untergrund), `UB::WasSectorLiberated` (Task 3).
- Produces: `AttackTarget` mit Untergrundzielen, `ApproachOf` für K15-1 (11443 wenn K15 nicht dem Spieler gehört, sonst 11739), K15-2 (19312), L15-2 (17522); Herkunftsebene nach `Ja25SAI_DetermineWhichLevelToAttackFrom`: K15-1 ← K15 Ebene 2, K15-2 ← L15 Ebene 2, L15-2 ← L15 Ebene 3.

- [ ] **Step 1: Failing Unit-Tests:** `AttackTarget` wählt K15-1, K15-2, L15-2 (Tabelle 5/3/2, 6/4/2, 5/3/1); J14-1, K14-1, L15-3 greifen nie an; ein Untergrundsektor als weitester stoppt Angriffe nicht mehr (alten Test `UB_StrategicAI_unittest.cc` ~117-123 umschreiben); `ApproachOf` K15-1 hängt an K15.
- [ ] **Step 2: Umsetzen** nach `Ja25 Strategic Ai.c:1984-2023, 2191-2327, 2403-2436`, Entscheidungen 1 bis 3; `OccupySector` im Untergrund über `FindUnderGroundSector` (Stolperfalle 3), `SendAttackers` mit Ebene (Stolperfalle 4).
- [ ] **Step 3: Failing Selbsttests** im Stil von `SelfTest_Attacks.cc`: `attack-k15-1` (Söldner dort, beide Angriffsfelder je nach K15), `attack-l15-2`, `attack-underground-empty` (niemand dort → Zahlen im Untergrund, `SectorInfo` von K15 und L15 unverändert, Suchen beim Betreten; Review Focus 3), `attack-underground-saveload` (Review Focus 2), Angriff während eines Sektorwechsels wird verschoben (Entscheidung 2). Review Focus 1 als Teil von `attack-k15-1`.
- [ ] **Step 4: Commit** `Let the strategic AI attack the complex`.

### Task 6: Durchgang und Dokumentation

**Files:**
- Modify: `SelfTest_Complex.cc` (oder eigener Selbsttest `complexwalk`), `src/game/SelfTest_Events.cc` (`quietweek`, falls nötig), `docs/unfinished-business/progress.md`, `README.md`, `naechste-schritte.md`

- [ ] **Step 1: Selbsttest `complexwalk`:** J14-1 → Südrand → K14-1 (auch ein Teil des Trupps; Prüfung `z > 1` in `OKForSectorExit` wie im Original), Tor öffnen, → K15-1 → K15-2 → Südrand → L15-2 → L15-3; Gegner unterwegs per Testhilfe entfernen. Endet beim Betreten von L15-3.
- [ ] **Step 2: Dokumentation:** `progress.md` (Patches 109, 123, 127, 166, 167, 171 mit 3b-Anteil, Entscheidungen 1-10, bekannte Grenzen), `README.md` (neue Selbsttests, Sichtprüfung Tunnel und Komplex), `naechste-schritte.md` (3b erledigt, weiter mit 3c; offene Punkte).
- [ ] **Step 3: Gesamtabnahme:** voller Build ohne neue Warnungen, `cargo test --workspace`, Unit-Tests, alle Selbsttests mit und ohne UB, ein JA2-Spielstand lädt.
- [ ] **Step 4: Commit** `Document the complex of Unfinished Business`.
