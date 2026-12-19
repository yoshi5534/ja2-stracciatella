# Unfinished Business, Etappe 2b (Gegenangriffe und Gegnerstärke) – Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Die Gegner von UB greifen den am weitesten vorgerückten Sektor des Spielers an, der erste Angriff trifft H7 am Morgen nach der Landung, und die Gegner sind so stark wie in UB.

**Architecture:** Die Strategie-KI von UB („Strategic AI 2.5“, `Ja25 Strategic Ai.c`) wird als eigener Teil des Moduls `src/game/UnfinishedBusiness/` nachgebaut. Ihr Zustand liegt in `g_gameStates`. Angriffe benutzen die vorhandenen Gegnergruppen des Spiels. Die Gegnerstärke nach PATCH136 ändert die Erzeugung der Soldaten, nur mit aktivem UB.

**Tech Stack:** C++20, GoogleTest, Selbsttests aus Etappe 1 bis 2a

**Spec:** `docs/superpowers/specs/2026-12-13-unfinished-business-design.md` (Etappe 2: „Gegenangriffe finden statt“)

**Vorlage:** Finished UB source, `Strategic/Ja25 Strategic Ai.c` (im Folgenden SAI.c), `Tactical/Ja25_Tactical.c`, `Tactical/Soldier Create.c`, `Strategic/Queen Command.c`, `Strategic/Strategic Movement.c`, `Strategic/PreBattle Interface.c`. Patches PATCH127, 136, 167, 189, 191.

## Global Constraints

- Branch `feature/unfinished-business`. Nicht pushen ohne Rückfrage, kein Upstream-PR. `ios-port` wird **nicht** gemergt.
- Commits als `yoshi5534 <yoshi5534@users.noreply.github.com>`. Keine Originaldateien aus JA2 oder UB, keine persönlichen Pfade in Commits und Dokumenten.
- Ohne aktive UB-Mod bleibt JA2 unverändert, auch beim Laden alter Spielstände. Das Dateiformat der Spielstände bleibt unverändert.
- UB wird nur über `UB::IsActive()` oder `UB::IsEnabledIn()` abgefragt. Abschaltungen aus 2a laufen weiter über ihre Schalter.
- Zustand im Spielstand liegt in `g_gameStates` mit dem Präfix `ub.`. `UB::STATE_VERSION` wird 3, die Mod-Version `0.3.0`; ältere UB-Spielstände werden wie in 2a abgelehnt.
- Zahlen kommen 1:1 aus dem UB-Code, außer wo dieser Plan eine Entscheidung nennt. `a+Rb` heißt `a + Random(b)`.
- Code-Stil der Nachbardateien: Tabs, keine Umformatierungen. Vor Cargo und CMake: `export PATH=$HOME/.cargo/bin:$PATH`.

## Entscheidungen gegenüber dem Original

Maßstab ist das Spielgefühl von UB, nicht Bit-Gleichheit (Spec).

1. **Abstand zwischen Prüfungen:** Das Original würfelt den Zufallsanteil (`Random(120)` Minuten) in jedem Frame neu, prüft also praktisch nach Ablauf des Grundabstands. Hier: genau der Grundabstand 300 / 180 / 120 Minuten (leicht / mittel / schwer).
2. **Zielfeld 17522:** Das Original schickt alle Angriffe ohne eigenes Feld an der Oberfläche auf Feld 17522. Hier: Feld 17522, wenn es auf der Karte begehbar ist, sonst der normale Rand aus der Angriffsrichtung.
3. **Angriffe im Untergrund** (K15-1, K15-2, L15-2) und alles um Tunnel, Lüfter und Komplex gehören zu Etappe 3. In 2b greift die KI nur Sektoren an der Oberfläche an. Ist der am weitesten vorgerückte Sektor einer im Untergrund, greift sie in 2b nicht an.
4. **Angriff auf H7:** Das Ereignis um 7:10 Uhr kommt wie im Original jeden Tag, wirkt aber nur, wenn H7 geladen ist und Söldner dort stehen. Eine Gruppe ohne Soldaten wird nicht erzeugt.
5. **Gegnerstärke:** Wie im Original ändert die Anpassung der Werte nach Schwierigkeit nur Verwaltungstruppen und Elite, nicht die normalen Soldaten und nicht Zivilisten. Für Sektoren ohne Wert im Original (H11, K16) gilt der Wert des Nachbarn: H11 wie I11 (19), K16 wie K15 (30).
6. **H8-Warnung** (ein Söldner sagt, man solle nicht zu lange bleiben) und John Kulba gehören zu Etappe 5. Das Ereignis für H8 wird in 2b nicht eingeplant.

## Review Focus

1. Ein Angriff kommt, während der Trupp gerade zwischen zwei Sektoren reist: kein Absturz, kein Kampf im leeren Sektor, der Angriff entfällt wie im Original.
2. Speichern während eine Angriffsgruppe unterwegs ist, dann laden: die Gruppe kommt an, der Kampf beginnt am richtigen Rand oder Feld.
3. Der Spieler verliert den angegriffenen Sektor: Fortschritt, Besitz und spätere Angriffe bleiben stimmig.
4. Mehrere Tage ohne Kampf in einem Sektor mit Wahrscheinlichkeit 0 (I11): keine Angriffe, keine wachsenden Werte.
5. JA2 ohne UB: keine neue Gruppe, kein neues Ereignis, gleiche Gegnerstärke wie vorher.

## Die Regeln

**Tabelle je Sektor** (Höchstwahrscheinlichkeit überall 60; Reihenfolge = `UB::CampaignOrder()`, H11 fehlt)

| Sektor | Grundzahl | Zufall | Zuwachs je Prüfung | Mindestwert vor Angriff |
|---|---|---|---|---|
| H7 | 2 | 2 | 3 | 0 |
| H8 | 2 | 2 | 3 | 5 |
| H9 | 4 | 3 | 1 | 15 |
| I9 | 2 | 2 | 7 | 0 |
| H10 | 2 | 2 | 7 | 0 |
| I10 | 2 | 3 | 10 | 0 |
| I11 | 0 | 0 | 0 | 20 |
| J11 | 3 | 2 | 3 | 0 |
| I12 | 3 | 2 | 3 | 0 |
| J12 | 3 | 2 | 3 | 0 |
| I13 | 2 | 2 | 1 | 0 |
| J13 | 4 | 3 | 1 | 15 |
| I13-1, J13-1, J14-1, K14-1, L15-3 | 0 | 0 | 0 | 0 |
| K15 | 6 | 3 | 2 | 0 |
| K15-1 | 5 | 3 | 2 | 0 |
| K15-2 | 6 | 4 | 2 | 0 |
| L15-2 | 5 | 3 | 1 | 0 |

**Ablauf einer Prüfung** (SAI.c 2050-2188), nur mit aktivem UB, in jedem Frame auf der taktischen und der Kartenansicht:
1. Nicht im Kampf, seit dem letzten Kampf mindestens 4 Stunden vergangen, seit der letzten Prüfung mindestens der Grundabstand. Dann `letzte Prüfung = jetzt`.
2. Ziel ist der am weitesten vorgerückte Sektor im Besitz des Spielers. Keiner, oder einer im Untergrund (Entscheidung 3): Ende.
3. `aktuell += Zuwachs`, höchstens 60. Ist `Mindestwert >= aktuell`: Ende. Angriff, wenn `Random(120) < aktuell`.
4. Ist schon eine Angriffsgruppe zu diesem Ziel unterwegs: Ende, der Wert bleibt. Sonst `aktuell = 0`. Zähler: gleiches Ziel wie beim letzten Angriff → `+1`, sonst `0` (am Anfang ist das letzte Ziel H7).
5. Reisen alle Söldner gerade oder gibt es keine: Ende, der Angriff ist verbraucht.
6. Anzahl Soldaten: `(Grundzahl + Zähler) + Random(Zufall + 2 × Zähler)`, höchstens `MAX_STRATEGIC_TEAM_SIZE`. Nur normale Soldaten.
7. **Söldner im Ziel:** Gruppe im Nachbarsektor aus der Angriffsrichtung erzeugen, Reisezeit 1 Minute, Absicht ASSAULT, Ankunft sofort, `ENEMY_INVASION_CODE`, Rückzug im Vorkampf-Bildschirm verboten, wenn ein Zielfeld gilt. **Keine Söldner im Ziel:** die Gegnerzahl des Sektors durch die Angreifer ersetzen und den Sektor dem Gegner geben.
8. In beiden Fällen merken: Gegner sollen die Söldner sofort suchen (für dieses Ziel).

**Richtung und Feld** (SAI.c 1946-2030): H10, I13 von Süden ohne Feld; J13 von Süden, Feld 20741; K15 von Osten, Feld 7277; alle anderen von Osten, Feld 17522 (Entscheidung 2).

**Zeit und Rücksetzen** (SAI.c 1644-1763): Immer wenn ein Sektor aus der Tabelle (ohne Gegner darin) den Besitzer wechselt und bei jedem Besitzwechsel eines Sektors außerhalb der Tabelle: `letzter Kampf = letzte Prüfung = jetzt`; alle aktuellen Werte halbieren, wenn die Suche noch gemerkt ist, sonst auf 0; Suche vergessen. Beim Spielstart: `letzter Kampf = letzte Prüfung = Tag 1, 7:00`, H7 gehört dem Spieler.

**Suchen** (PATCH167, 191; SAI.c 2329-2401): Wird der gemerkte Sektor betreten, bekommen alle Gegner darin: Geräusch auf das Kartenzentrum (oder einen zufälligen Söldner), Alarmstufe gelb, Schlüssel, Befehl SEEKENEMY. Beim Kampfbeginn in diesem Sektor gilt `ENEMY_INVASION_CODE`.

**Feld statt Rand** (PATCH189): Gilt ein Zielfeld, kommen die Angreifer alle auf diesem Feld an statt an einem Rand.

**Erster Angriff auf H7** (SAI.c 160-241): Täglich um 7:10 Uhr, nur wenn H7 geladen ist und Söldner dort sind. Aus H8: je Gruppe (Verwaltung, Soldaten, Elite) mit mehr als 1 Mann ziehen `n/3 + Random(3)` ab, von H8 abziehen, als Gruppe von H8 nach H7 schicken, Reisezeit 10, Ankunft nach 1 Sekunde, ohne Zielfeld.

**Gegnerstärke** (PATCH136):
- `CalcDifficultyModifier`: +10 schwer, +5 mittel, +0 leicht; +5 wenn der höchste Fortschritt > 0; `+ Fortschritt × 50 / 100`; `+ Ortswert`; 0 bis 100.
- Ortswert: H7 4, H8 8, H9 14, H10 12, I9 12, I10 16, I11 19, H11 19, I12 22, J11 22, I13 (jede Ebene) 22, J12 22, J13 26, J13-1 15, J14-1 35, K14-1 35, K15 30, K16 30, K15-1 28, K15-2 35, L15-2 40, L15-3 40.
- `RandomizeRelativeLevel`: `Wurfmodifikator = Ortswert / 4 − 5`.
- Werte nach Schwierigkeit (Verwaltung und Elite, ohne Profil): Beweglichkeit, Geschick, Lebenspunkte, Treffsicherheit, Kraft, Weisheit, Führung je `± 10 %` (leicht −10, mittel 0, schwer +10), kaufmännisch gerundet, 0 bis 100.
- Erfahrungsstufe nach dem Laden eines Sektors (nicht beim Laden eines Spielstands, nur mit Gegnern): leicht `d = P2 − E2`, bei `d < 0` alle Gegner um `max(d, −2)`; mittel unverändert; schwer `d = Pmax − Emax`, bei `d > 0` alle Gegner um +1. P2/E2 und die Grenzen wie in `Ja25_Tactical.c` 1170-1413.

## Bekannte Grenzen nach Etappe 2b

- Keine Angriffe im Untergrund, kein Tunnel- und Komplexverhalten (Etappe 3).
- Keine Warnung in H8, kein John Kulba (Etappe 5).
- Gefangennahme in automatisch berechneten Gefechten bleibt ungetestet, wenn Task 4 sie nicht abdeckt.

---

### Task 1: Zustand und Regeln

**Files:**
- Create: `src/game/UnfinishedBusiness/UB_StrategicAI.{h,cc}`, `UB_StrategicAI_unittest.cc`
- Modify: `src/game/UnfinishedBusiness/UB_Campaign.cc` (`SetSectorOwned`), `UB_GameStart.h` (`STATE_VERSION`), `assets/mods/unfinished-business/manifest.json`, `src/game/UnfinishedBusiness/CMakeLists.txt`

**Interfaces** (Namespace `UB`):
- `struct AttackRule { SGPSector sector; UINT8 base, random, increase, minimum; };` und `std::span<AttackRule const> AttackRules();` — 21 Einträge, Reihenfolge wie `CampaignOrder()`
- `UINT32 MinutesBetweenChecks(UINT8 difficulty);`
- `struct AttackState { /* aktuell je Sektor, unterwegs je Sektor, letzter Kampf, letzte Prüfung, letztes Ziel, Zähler, Suche */ };` mit `AttackState LoadAttackState();` und `void SaveAttackState(AttackState const&);` über `g_gameStates` (`ub.sai.*`)
- `std::optional<size_t> AttackTarget(std::vector<SGPSector> const& owned);` — Index in `AttackRules()`, `nullopt` im Untergrund
- `enum class AttackDecision { NotYet, NoAttack, Attack };` und `AttackDecision RaiseAttackChance(AttackState&, size_t target, UINT32 roll);` — `roll` ist `Random(120)`
- `UINT8 AttackSize(AttackRule const&, UINT32 counter, UINT32 roll);`
- `void InitAttackState();` (Spielstart) und `void NoteOwnerChanged(SGPSector const&, bool had_enemies);` (Zeiten und Rücksetzen)

- [x] **Step 1: Failing Unit-Tests:** Tabelle (alle 21 Zeilen), Abstände 300/180/120, Ziel bei H7…J12, nichts im Untergrund und bei leerem Besitz, Zuwachs mit Deckel 60, Mindestwert (H9 greift erst ab 16 an), Zähler und Größe (`AttackSize` mit Zähler 0 und 2), Rücksetzen halbiert nur mit gemerkter Suche, Speichern und Laden des Zustands ergibt denselben Zustand.
- [x] **Step 2: Implementieren, grün.** `SetSectorOwned` ruft `NoteOwnerChanged` an der Stelle, an der das Original die Zeiten setzt (auch vor der Prüfung auf Gegner, für Sektoren außerhalb der Tabelle).
- [x] **Step 3:** `STATE_VERSION` 3, Mod-Version `0.3.0`; Selbsttests `newgame`, `saveload`, `ubsave-refused` anpassen, alle grün.
- [x] **Step 4: Commit** `Add the attack rules of Unfinished Business`.

### Task 2: Gegenangriffe

**Files:**
- Modify: `src/game/GameScreen.cc`, `src/game/Strategic/MapScreen.cc` (Prüfung je Frame), `src/game/Strategic/Queen_Command.cc` (Feld statt Rand, PATCH189), `src/game/Strategic/Strategic_Movement.cc` (Kampfbeginn PATCH191, Ankunft setzt „unterwegs“ zurück), `src/game/Strategic/PreBattle_Interface.cc` und `StrategicMap.cc` (Suchen, PATCH167), `UB_StrategicAI.cc`
- Create: `src/game/SelfTest_Attacks.{h,cc}`

**Interfaces:**
- Consumes: Task 1.
- Produces: `void UB::UpdateStrategicAI();` (je Frame), `void UB::OnAttackersArrived(GROUP const&);`, `GridNo UB::AttackGridNo();` (`NOWHERE` wenn keins), `bool UB::ShouldEnemiesSeek(SGPSector const&);`, `void UB::LetEnemiesSeek();`

- [x] **Step 1: Failing Selbsttest `counterattack`** (UB, schwer): Trupp landet, H8 wird eingenommen (wie `takesector`). Zeit läuft in großen Schritten. Prüfen: vor Ablauf von 4 Stunden nach dem Kampf keine Gruppe; danach höchstens nach 120 Minuten je Prüfung; wenn angegriffen wird, kommt eine Gruppe aus H9 (Osten), nur Soldaten, Größe im erlaubten Bereich, Kampf beginnt in H8 mit `ENEMY_INVASION_CODE`, ohne Rückzug, die Gegner sind auf Feld 17522 oder am Ostrand (Entscheidung 2). Zweiter Teil: Trupp verlässt H8 nach H7; der nächste Angriff ersetzt die Gegnerzahl in H8 und gibt den Sektor dem Gegner. Betritt der Trupp H8 wieder, suchen die Gegner (Befehl SEEKENEMY).
  Ohne UB: keine Gruppe, kein Wechsel der Gegnerzahl in acht Stunden.
- [x] **Step 2: Fehlschlag prüfen, umsetzen, grün.** Angriffsgruppen über `CreateNewEnemyGroupDepartingFromSector`, Ankunft per `EVENT_GROUP_ARRIVAL`. Das Feld statt Rand (PATCH189) nur, wenn `UB::AttackGridNo()` gilt; JA2 bleibt unverändert.
- [x] **Step 3: Review Focus 1 bis 4** als Teile von `counterattack` oder eigene kurze Tests: Angriff während der Reise, Speichern mit Gruppe unterwegs, Verlust des Sektors, I11 als vorderster Sektor.
- [x] **Step 4: Commit** `Let the enemies of Unfinished Business attack`.

### Task 3: Erster Angriff auf H7

**Files:**
- Modify: `src/game/Strategic/Game_Event_Hook.{h,cc}` (neues Ereignis, Nummer 79, im Spielstand stabil), `UB_StrategicAI.cc`, `UB_GameStart.cc` oder `Campaign_Init.cc` (täglich 7:10 Uhr einplanen), `SelfTest_Attacks.cc`

**Interfaces:**
- Produces: `EVENT_UB_ATTACK_START_SECTOR = 79`, `void UB::AttackStartSectorIfStillThere();`

- [x] **Step 1: Failing Selbsttest `h7attack`:** neues Spiel, Trupp landet und bleibt; spätestens um 7:12 Uhr kommt eine Gruppe aus H8 nach H7, ihre Größe passt zu den abgezogenen Gegnern, H8 hat entsprechend weniger. Zweiter Lauf: der Trupp ist um 7:10 Uhr schon nach H8 unterwegs → kein Angriff. Ohne UB: kein Ereignis 79 in der Warteschlange.
- [x] **Step 2: Umsetzen, grün.** Keine Gruppe ohne Soldaten (Entscheidung 4).
- [x] **Step 3: Commit** `Attack the crash site in the first morning`.

### Task 4: Gegnerstärke

**Files:**
- Modify: `src/game/Tactical/Soldier_Create.cc`, `src/game/Strategic/StrategicMap.cc` (Ende von `PrepareLoadedSector`), `UB_Campaign.{h,cc}` oder neue `UB_EnemyStrength.{h,cc}` mit Unit-Tests

**Interfaces:**
- Produces: `UINT8 UB::LocationModifier(SGPSector const&);`, `INT8 UB::ScaleStat(INT8 stat, UINT8 difficulty);`, `INT8 UB::ExpLevelShift(UINT8 difficulty, std::vector<UINT8> const& mercs, std::vector<UINT8> const& enemies);`, `UINT8 UB::ShiftedExpLevel(UINT8 old, INT8 shift);`

- [x] **Step 1: Failing Unit-Tests:** alle Ortswerte der Tabelle; `ScaleStat` mit Rundung (z. B. 75 leicht → 68, laut Original 67, 75 schwer → 83, 95 schwer → 100); `ExpLevelShift` für die Fälle aus `Ja25_Tactical.c`; `ShiftedExpLevel` mit den Grenzen 1, 2 und 10.
- [x] **Step 2: Implementieren, nur mit aktivem UB.** JA2 bleibt bei den alten Faktoren und der Entfernung zum Palast.
- [x] **Step 3: Selbsttest `strength`:** auf leicht und schwer H9 betreten; Mittelwerte der Treffsicherheit der Elite und der Erfahrungsstufen liegen im erwarteten Bereich; ohne UB unverändert gegenüber dem Stand vor dem Task (Werte vorher aufschreiben).
- [x] **Step 4: Commit** `Make the enemies of Unfinished Business as strong as in the original`.

### Task 5: Dokumentation und Abnahme

**Files:**
- Modify: `docs/unfinished-business/progress.md`, `README.md`, `naechste-schritte.md`

- [x] **Step 1:** `progress.md`: PATCH127, 136, 167, 189, 191 mit Status, bekannte Grenzen aus diesem Plan, Entscheidungen 1 bis 6.
- [x] **Step 2:** `naechste-schritte.md`: 2b erledigt, nächster Schritt Etappe 3.
- [x] **Step 3: Gesamtabnahme:** voller Build ohne neue Warnungen, `cargo test --workspace`, Unit-Tests, alle Selbsttests mit und ohne UB, ein vorhandener JA2-Spielstand lädt.
- [x] **Step 4: Commit** `Document the counterattacks of Unfinished Business`.
