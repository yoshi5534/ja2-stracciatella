# Unfinished Business, Etappe 1 – Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Unter Linux startet mit den UB-Daten ein neues UB-Spiel, der Trupp steht in H7, und alle 24 UB-Karten laden in einem automatischen Test.

**Architecture:** Die Mod `unfinished-business` schaltet UB ein. Rust hängt dann die UB-Originaldateien als eigene Datenebene ein, C++ fragt über `UB::IsActive()` ab und leitet Kartenpfade und Spielstart um. Ein Selbsttest, der ohne Fenster im echten Spielablauf läuft, prüft das mit den Originaldaten.

**Tech Stack:** C++20, Rust (Workspace `rust/`), CMake, GoogleTest, SDL3 (`offscreen`-Treiber für den Selbsttest)

**Spec:** `docs/superpowers/specs/2026-12-13-unfinished-business-design.md`

## Global Constraints

- Arbeitsordner: `/pfad/zum/repo`, Branch `feature/unfinished-business`. Nicht nach `ios-port` mergen, kein Upstream-PR.
- Commits als `yoshi5534 <yoshi5534@users.noreply.github.com>` (repo-lokal gesetzt). Keine Originaldateien aus JA2 oder UB committen.
- Ohne aktive UB-Mod bleibt JA2 unverändert, auch beim Laden alter Spielstände.
- UB wird nur über `UB::IsActive()` bzw. `UB::IsEnabledIn()` abgefragt, nie über einen Vergleich der Mod-ID an anderer Stelle.
- Mod-ID: `unfinished-business`. UB-Ordner: `Data-UB` neben `Data`. Schlüssel in `ja2.json`: `unfinished_business_dir`. Zustand im Spielstand: Präfix `ub.`.
- Ebenen, wichtigste zuerst: eigener Datenordner, Mods, `externalized`, UB-Originaldateien, JA2-Originaldateien.
- Vor jedem Cargo- oder CMake-Aufruf: `export PATH=$HOME/.cargo/bin:$PATH`. Build-Verzeichnis: `/pfad/zum/build`. Nichts Großes nach `/tmp`.
- Code-Stil der Nachbardateien: Tabs, keine Umformatierungen.

**Pfade für die Tests mit Originaldaten**
- JA2: `/pfad/zu/JA2`
- UB: `/pfad/zu/UB/data`
- JA2-Spielstand: `/pfad/zu/SavedGames/Auto01.sav`

## Review Focus

1. `unfinished_business_dir` zeigt auf den Spielordner statt auf dessen `data`-Ordner, oder `Data-UB` ist leer: verständliche Meldung mit dem geprüften Pfad statt Absturz (Task 1).
2. UB-Mod wieder ausgeschaltet, Pfad steht noch in `ja2.json`: reines JA2, keine UB-Datei sichtbar (Task 1).
3. Anheuern, speichern, laden, weiter anheuern, dann erst landen: keine zwei Söldner auf demselben Feld (Task 4).
4. Mehr als sechs Söldner beim Start: alle stehen auf verschiedenen Feldern in H7 (Task 4).
5. JA2-Spielstand in UB laden oder umgekehrt, auch per Schnellladen: Meldung, und das laufende Spiel bleibt unversehrt (Task 5).

## Bekannte Grenzen nach Etappe 1

Sie kommen in die Fortschrittsliste (Task 6) und werden hier **nicht** behoben:
- Arulco-Strategie, -Städte, -E-Mails und -Händler sind noch aktiv (Etappe 2 und 4).
- UB belegt Nummern von JA2-Gegenständen neu. Bis Etappe 4 kann Ausrüstung aus der UB-`prof.dat` falsch heißen oder aussehen.
- `K16.DAT` hat als einzige Karte kein UB-Radarbild. UB liest es aus der Kartendatei (PATCH118, Etappe 2). Bis dahin erscheint das Radarbild von Arulco.
- Jerry, Absturzszene und Absturzanimation folgen in Etappe 5.
- Die Bewegungskosten sind noch die von Arulco (PATCH110, Etappe 2). Wer einen Sektor ohne UB-Karte betritt, bekommt einen Ladefehler, nie eine Arulco-Karte.

## Dateien

| Datei | Aufgabe |
|---|---|
| `rust/stracciatella/src/config/engine_options.rs`, `ja2_json.rs` | neues Feld `unfinished_business_dir` |
| `rust/stracciatella/src/vfs/mod.rs` | UB-Datenebene und Prüfung |
| `assets/mods/unfinished-business/` | Manifest und `data/game.patch.json` |
| `src/game/UnfinishedBusiness/UnfinishedBusiness.{h,cc}` | Aktivierung, Kartenpfad, Spielstandregel |
| `src/game/UnfinishedBusiness/UB_GameStart.{h,cc}` | Landung in H7 |
| `src/game/UnfinishedBusiness/*_unittest.cc` | Unit-Tests ohne Originaldaten |
| `src/game/SelfTest.{h,cc}`, `tools/selftest.sh` | Selbsttest mit Originaldaten |
| `docs/unfinished-business/` | Fortschrittsliste und Anleitung |

---

### Task 1: Mod und UB-Datenebene

**Files:**
- Create: `assets/mods/unfinished-business/manifest.json`, `assets/mods/unfinished-business/data/game.patch.json`
- Modify: `rust/stracciatella/src/config/engine_options.rs`, `rust/stracciatella/src/config/ja2_json.rs`, `rust/stracciatella/src/vfs/mod.rs`
- Test: `mod tests` in `ja2_json.rs` und `vfs/mod.rs`

**Interfaces:**
- Produces: `EngineOptions::unfinished_business_dir: PathBuf` (leer = Standard); `pub const UNFINISHED_BUSINESS_MOD_ID: &str = "unfinished-business"` in `vfs/mod.rs`; bei aktiver Mod sind die UB-Karten im VFS als `campaigns/unfinished business/<name>.dat` lesbar.

- [ ] **Step 1: Failing Tests schreiben.** In `vfs/mod.rs` einen Helfer `fn add_ub_data(dir: &Path)`, der `campaigns/unfinished business/h7.dat` mit Inhalt `ub` und `shared.txt` mit Inhalt `ub` anlegt, dazu einen Helfer für `game_dir/data` mit `empty.slf` und `shared.txt` = `ja2` sowie für die Mod-Ordner. Tests:

| Test | Aufbau | Erwartung |
|---|---|---|
| `ub_layer_should_be_above_vanilla` | Mod an, `game_dir/Data-UB` | `shared.txt` liest `ub` |
| `ub_layer_should_be_below_externalized` | zusätzlich `externalized/shared.txt` = `ext` | liest `ext` |
| `ub_dir_option_should_win_over_default` | `unfinished_business_dir` gesetzt, kein `Data-UB` | `h7.dat` lesbar |
| `ub_dir_should_be_case_insensitive` | Ordner heißt `data-ub` | `h7.dat` lesbar |
| `ub_layer_should_not_exist_without_mod` | Mod aus, Option gesetzt, `Data-UB` vorhanden | `h7.dat` nicht vorhanden, `shared.txt` = `ja2` |
| `missing_ub_dir_should_fail` | Mod an, kein Ordner | `unwrap_err()`, Text enthält `Data-UB` und `Unfinished Business` |
| `ub_dir_without_ub_maps_should_fail` | Mod an, Option zeigt auf Ordner ohne `h7.dat` | `unwrap_err()`, Text enthält den geprüften Pfad und `MAPS.SLF` |

  In `ja2_json.rs`: `unfinished_business_dir_should_be_read` (`{ "unfinished_business_dir": "/ub" }` → `PathBuf::from("/ub")`) und `unfinished_business_dir_should_survive_write`.

- [ ] **Step 2: Fehlschlag prüfen.** `cd rust && cargo test -p stracciatella unfinished_business; cargo test -p stracciatella ub_` → Kompilierfehler wegen des fehlenden Felds.
- [ ] **Step 3: Feld** in `EngineOptions` (Default `PathBuf::from("")`) und `Ja2JsonContent` (`Option<PathBuf>`) ergänzen, in `apply_to_engine_options` und `write` wie `save_game_dir` behandeln.
- [ ] **Step 4: Datenebene** in `Vfs::init` zwischen `externalized_layer` und `data_dir_layer`, nur wenn `engine_options.mods` die Mod-ID enthält. Ordner: die Option, sonst `Data-UB` in `vanilla_game_dir`, beide über `resolve_existing_components`. Danach `add_dir` und `add_slf_files_from(layer, false)`. Zum Schluss prüfen, ob `campaigns/unfinished business/h7.dat` in einer der **neu hinzugefügten** Ebenen liegt, sonst `VfsInitError` mit diesem Text:

```text
Unfinished Business data not found in `{path}`. Copy the `data` folder of your Unfinished Business installation (the one with MAPS.SLF) to `Data-UB` next to `Data`, or set "unfinished_business_dir" in ja2.json.

Keine Daten von Unfinished Business in `{path}` gefunden. Kopiere den Ordner `data` deiner Unfinished-Business-Installation (der mit MAPS.SLF) als `Data-UB` neben `Data` oder setze "unfinished_business_dir" in ja2.json.
```

- [ ] **Step 5: Mod anlegen.** `manifest.json`: Name `Unfinished Business`, Version `0.1.0`, Beschreibung nennt, dass die Originaldaten nötig sind. `data/game.patch.json` ersetzt `/campaign/start_sector` durch `"H7"` und `/campaign/start_sector_revealed` durch `false`.
- [ ] **Step 6: Tests grün.** `cd rust && cargo test -p stracciatella && cargo fmt --check && cargo clippy -p stracciatella -- -D warnings` → alles PASS.
- [ ] **Step 7: Commit** `Add Unfinished Business mod and data layer`.

---

### Task 2: `UB`-Kern und Kartenpfade

**Files:**
- Create: `src/game/UnfinishedBusiness/{CMakeLists.txt,UnfinishedBusiness.h,UnfinishedBusiness.cc,UnfinishedBusiness_unittest.cc}`
- Modify: `src/game/CMakeLists.txt` (`add_and_include_subdirectory("UnfinishedBusiness")`), `src/externalized/DefaultContentManager.cc` (`getMapPath`)

**Interfaces:**
- Consumes: `GCM->getEnabledMods()`, liefert Paare aus Mod-ID und Version.
- Produces, Namespace `UB`:
  - `using ModList = std::vector<std::pair<ST::string, ST::string>>;`
  - `bool IsEnabledIn(ModList const& mods);`
  - `bool IsActive();` — `IsEnabledIn(GCM->getEnabledMods())`
  - `ST::string MapResourcePath(ST::string const& mapName);`

- [ ] **Step 1: Build-Verzeichnis einrichten.** `cmake -S . -B /pfad/zum/build -DCMAKE_BUILD_TYPE=Debug -DWITH_UNITTESTS=ON -DWITH_RUST_BINARIES=OFF -DBUILD_LAUNCHER=OFF`, dann `cmake --build /pfad/zum/build -j4` und `cd /pfad/zum/build && ./ja2 -unittests` → alle bisherigen Tests PASS. Anzahl notieren. Das ist die Vergleichsbasis.
- [ ] **Step 2: Failing Tests** (nach dem Muster der vorhandenen `*_unittest.cc`, nur bei `WITH_UNITTESTS` eingebunden):

```cpp
TEST(UnfinishedBusiness, enabledOnlyWithItsMod)
{
	EXPECT_FALSE(UB::IsEnabledIn({}));
	EXPECT_FALSE(UB::IsEnabledIn({{"generous-rebels", "1.0.0"}}));
	EXPECT_TRUE(UB::IsEnabledIn({{"generous-rebels", "1.0.0"}, {"unfinished-business", "0.1.0"}}));
}

TEST(UnfinishedBusiness, mapsComeFromTheCampaignFolder)
{
	EXPECT_EQ(UB::MapResourcePath("H7.dat"), "campaigns/unfinished business/H7.dat");
	EXPECT_EQ(UB::MapResourcePath("J13_b1.dat"), "campaigns/unfinished business/J13_b1.dat");
}
```

- [ ] **Step 3: Fehlschlag prüfen** (Build bricht wegen fehlender Datei ab), dann die vier Funktionen implementieren.
- [ ] **Step 4: `DefaultContentManager::getMapPath`** gibt bei `UB::IsEnabledIn(getEnabledMods())` `UB::MapResourcePath(mapName)` zurück, sonst wie bisher. Es gibt **keinen** Rückfall auf `maps/`.
- [ ] **Step 5:** Build, `./ja2 -unittests --gtest_filter='UnfinishedBusiness.*'`, danach alle Unit-Tests → PASS.
- [ ] **Step 6: Commit** `Load Unfinished Business maps from their campaign folder`.

---

### Task 3: Selbsttest ohne Fenster, alle Karten laden

**Files:**
- Create: `src/game/SelfTest.h`, `src/game/SelfTest.cc`, `tools/selftest.sh`
- Modify: `src/game/CMakeLists.txt`, `src/game/GameLoop.cc` (Aufruf am Anfang von `GameLoop()`)

**Interfaces:**
- Consumes: `UB::IsActive()`.
- Produces: `namespace SelfTest { void Update(); }`, nur bei `WITH_UNITTESTS` gebaut und aufgerufen. Umgebungsvariablen `JA2_SELFTEST=<name>` und `JA2_SELFTEST_SAVE=<Spielstandname ohne Endung>`. Skript: `tools/selftest.sh <build> <ja2-game-dir> <ub-data-dir|-> <test> [spielstand.sav]`, Exit 0 = bestanden, 1 = fehlgeschlagen, 77 = Daten fehlen.

- [ ] **Step 1: Skript.** Es legt mit `mktemp -d` unter `${SELFTEST_TMP:-/pfad/zu/arbeitsdateien}` ein eigenes `HOME` mit `.ja2/ja2.json` an (`game_dir`, `resversion` `ENGLISH`, `nosound`; mit UB-Ordner zusätzlich `mods` und `unfinished_business_dir`), kopiert den Spielstand hinein, startet `./ja2` im Build-Ordner mit `SDL_VIDEO_DRIVER=offscreen SDL_AUDIO_DRIVER=dummy TMPDIR=$HOME/tmp` und `timeout 300` und räumt danach auf. Bestanden ist nur Exit 0 **und** die Zeile `SELFTEST PASS <test>`. Bei Fehlern gibt es die letzten 40 Logzeilen aus.
- [ ] **Step 2: Failing Run.** `tools/selftest.sh /pfad/zum/build <JA2> <UB> maps` → Exit 1 (Timeout, der Test existiert noch nicht).
- [ ] **Step 3: `SelfTest::Update()`** als Zustandsautomat, ein Schritt pro Frame, ohne Variable sofort zurück. Ablauf: auf `MAINMENU_SCREEN` warten, Test ausführen, `SELFTEST PASS <name>` oder `SELFTEST FAIL <name>: <grund>` auf stdout schreiben, flushen, `std::_Exit(0)` bzw. `(1)`. Nach 3.000 Frames oder bei einer Exception: FAIL. Unbekannter Name: FAIL.
- [ ] **Step 4: Test `maps`.** FAIL, wenn `!UB::IsActive()`. Holt alle `dat`-Dateien über `GCM->getAllFiles("campaigns/unfinished business", "dat")`, verlangt genau 24, ruft für jede `LoadWorld(<dateiname>)` auf und sammelt alle Fehler, statt beim ersten abzubrechen. Nach jedem Laden muss `gfWorldLoaded` gesetzt sein. Bekommt der Lader Karten nur nach einem begonnenen Spiel sauber geladen, vorher `InitNewGame()` aufrufen.
- [ ] **Step 5: Laufen lassen.** Erwartet: `SELFTEST PASS maps`. Scheitert eine Karte, liegt das im Umfang dieses Tasks: Ursache am UB-Lader (`src_common/game/TileEngine/worlddef.c`, PATCH118) klären und mit eigenem Commit beheben.
- [ ] **Step 6: Gegenprobe JA2.** Test `load` ergänzen: lädt `JA2_SELFTEST_SAVE` mit `LoadSavedGame`, wartet bis `MAP_SCREEN` oder `GAME_SCREEN`, PASS ohne Exception. `tools/selftest.sh <build> <JA2> - load <Auto01.sav>` → PASS.
- [ ] **Step 7: Commit** `Add headless self test and load all Unfinished Business maps`.

---

### Task 4: Neues Spiel bis H7

**Files:**
- Create: `src/game/UnfinishedBusiness/UB_GameStart.{h,cc}`, `src/game/UnfinishedBusiness/UB_GameStart_unittest.cc`
- Modify: `src/game/Tactical/Merc_Hiring.cc` (`HireMerc`, `MercArrivesCallback`), `src/game/GameScreen.cc` (`InitHelicopterEntranceByMercs`), `src/game/GameInitOptionsScreen.cc` (Intro), `src/game/Strategic/Game_Init.cc` (`InitNewGame`), `src/game/TileEngine/RenderWorld.cc` (`ExamineZBufferRect`), `src/game/SelfTest.cc`

**Interfaces:**
- Consumes: `UB::IsActive()`, `SelfTest`, Skript aus Task 3.
- Produces, Namespace `UB`:
  - `INT16 PickCrashGridNo(std::vector<INT16> const& taken);`
  - `void PlaceAtCrashSite(SOLDIERTYPE& s);` — setzt `INSERTION_CODE_GRIDNO` und das Feld
  - `void BeginAtCrashSite();` — ersetzt den Hubschrauberflug beim Spielstart
  - `void InitNewGameState();` — setzt `g_gameStates` `ub.version` = `int32_t` 1
  - `constexpr int32_t STATE_VERSION = 1;`

- [ ] **Step 1: Failing Unit-Tests.** Die Felder stammen aus UB (`InitializeHeliGridnoAndTime`, `GetInitialHeliGridNo`):

```cpp
TEST(UBGameStart, crashSiteUsesEachTileOnce)
{
	std::vector<INT16> taken;
	for (INT16 const expected : {14947, 15584, 15754, 16232, 16067, 16230})
	{
		EXPECT_EQ(UB::PickCrashGridNo(taken), expected);
		taken.push_back(expected);
	}
	EXPECT_EQ(UB::PickCrashGridNo(taken), 16233);
}

TEST(UBGameStart, freedTileIsUsedAgain)
{
	EXPECT_EQ(UB::PickCrashGridNo({14947, 15754}), 15584);
}
```

- [ ] **Step 2: Fehlschlag prüfen, `PickCrashGridNo` implementieren, Tests grün.** Zustandslos, damit Speichern und Laden vor der Landung nichts durcheinanderbringt.
- [ ] **Step 3: Failing Selbsttest `newgame`.** Ablauf: `gGameOptions` auf leicht, realistisch; `InitNewGame()`; acht Söldner mit `HireMerc` (Profile 0 bis 7, Vertrag 7 Tage, `fCopyProfileItemsOver`, `fUseLandingZoneForArrival`); auf `MAP_SCREEN` wechseln; `SetGameTimeCompressionLevel(TIME_COMPRESS_5MINS)`; auf `GAME_SCREEN` und 100 weitere Frames warten. Mit UB prüfen:
  - `gWorldSector == SGPSector(7, 8, 0)` und `gfWorldLoaded`
  - alle acht: `bInSector`, `sSector` gleich H7, `bLife >= OKLIFE`, gültiges `sGridNo`, alle acht Felder verschieden, `ubStrategicInsertionCode != INSERTION_CODE_CHOPPER`
  - `gfTacticalDoHeliRun` und `gfFirstHeliRun` sind FALSE, `DidGameJustStart()` ist false, die UI ist nicht gesperrt
  - `g_gameStates.Get<int32_t>("ub.version") == 1`

  Ohne UB (Gegenprobe): `gWorldSector` ist A9, die Söldner haben `INSERTION_CODE_CHOPPER`, der Schlüssel `ub.version` fehlt.
- [ ] **Step 4: Fehlschlag prüfen** mit UB (erwartet: FAIL wegen `CHOPPER`), ohne UB muss die Gegenprobe schon jetzt bestehen.
- [ ] **Step 5: Spielstart umleiten**, jede Stelle nur bei `UB::IsActive()`:
  - `HireMerc`: Ist `DidGameJustStart()`, nach dem Kopieren der Einfügedaten `UB::PlaceAtCrashSite(*s)`. Belegt sind die Felder aller `OUR_TEAM`-Söldner mit `INSERTION_CODE_GRIDNO`.
  - `MercArrivesCallback`: Solange `DidGameJustStart()` gilt, den Wechsel auf den Hubschrauber und den Ankunftsspruch überspringen. Spätere Ankünfte bleiben wie in JA2.
  - `InitHelicopterEntranceByMercs`: Zeitsprung wie bisher, danach `UB::BeginAtCrashSite()` statt der beiden Hubschrauber-Flags: `SyncStrategicTurnTimes()`, `InternalLocateGridNo(15427, TRUE)`, `SetGameTimeCompressionLevel(TIME_COMPRESS_X1)`. `fDidGameJustStart = FALSE` gilt für beide Zweige.
  - `InitNewGame`: nach `ResetGameStates()` `UB::InitNewGameState()`.
  - Optionsbildschirm: Ziel `INIT_SCREEN` statt `INTRO_SCREEN`, kein `SetIntroType(INTRO_BEGINING)` (PATCH058).
  - `ExamineZBufferRect`: in H7 an der Oberfläche sofort zurück (PATCH121).
- [ ] **Step 6: Grün.** Unit-Tests, `newgame` mit UB, `newgame` ohne UB, `maps`, `load` → alle PASS. Danach `newgame` mit UB fünfmal hintereinander, weil Zufall im Spiel ist.
- [ ] **Step 7: Commit** `Start new Unfinished Business games at the crash site in H7`.

---

### Task 5: Spielstände trennen

**Files:**
- Modify: `src/game/UnfinishedBusiness/UnfinishedBusiness.{h,cc}`, `UnfinishedBusiness_unittest.cc`, `src/game/SaveLoadGame.cc` (`LoadSavedGame`), `src/game/SelfTest.cc`

**Interfaces:**
- Consumes: `UB::ModList`, `SaveGameInfo::mods()`.
- Produces: `bool UB::CanLoadSave(ModList const& save_mods, bool ub_active);`

- [ ] **Step 1: Failing Unit-Test** `savesStayInTheirCampaign`: erlaubt sind UB in UB, JA2 in JA2 und alte Spielstände ohne Mod-Liste (`{}`) in JA2. Verboten sind `{}` in UB, JA2 in UB und UB in JA2.
- [ ] **Step 2: Implementieren, Test grün.**
- [ ] **Step 3: Failing Selbsttest `saveload`** (mit UB): Ablauf von `newgame`, `SaveGame("selftest", "selftest")`, `LoadSavedGame("selftest")`, dann dieselben Prüfungen wie nach der Landung und `ub.version == 1`. Anschließend `LoadSavedGame(JA2_SELFTEST_SAVE)` mit dem JA2-Spielstand: Es muss `std::runtime_error` fliegen, und das laufende Spiel ist danach unverändert (`gWorldSector` H7, acht Söldner vorhanden).
- [ ] **Step 4: Prüfung in `LoadSavedGame` ganz am Anfang**, vor dem Dead-is-Dead-Speichern und vor `TrashAllSoldiers()`: `SaveGameInfo` lesen, bei Verstoß `std::runtime_error` werfen. Der Ladebildschirm zeigt diesen Text bereits an. Texte:
  - `This game was saved in Jagged Alliance 2 and cannot be loaded in Unfinished Business.`
  - `This game was saved in Unfinished Business and cannot be loaded in Jagged Alliance 2.`
- [ ] **Step 5: Schnellladen prüfen.** `DoQuickLoad` folgen: Endet es nicht im selben Fehlerdialog, dort abfangen und den Text mit einer Nachrichtenbox zeigen.
- [ ] **Step 6: Grün.** Alle Unit-Tests; `saveload`, `newgame`, `maps` mit UB; `newgame`, `load` ohne UB → PASS.
- [ ] **Step 7: Commit** `Keep Unfinished Business and Jagged Alliance 2 saves apart`.

---

### Task 6: Fortschrittsliste, Anleitung und Abnahme

**Files:**
- Create: `docs/unfinished-business/progress.md`, `docs/unfinished-business/README.md`

- [ ] **Step 1: `progress.md`** aus `/pfad/zu/arbeitsdateien/ub/patches.csv` erzeugen: alle Zeilen der Prioritäten 1 (31) und 2 (102) sowie PATCH041/042, mit Patch, Bereich, Beschreibung, Status und Commit oder Grund. Status: `offen`, `erledigt`, `schon vorhanden`, `weggelassen`. „Merged“, „Externalized“ und „Already there“ werden `schon vorhanden`, ein JSON-Wert, den die Mod noch nicht setzt, bleibt `offen`. Teilweise umgesetzte Patches (058, 118) bleiben `offen` mit Hinweis. Darüber ein Abschnitt „Bekannte Grenzen“ mit der Liste aus diesem Plan.
- [ ] **Step 2: Anzahl prüfen:** 133 Zeilen der Prioritäten 1 und 2, plus zwei.
- [ ] **Step 3: `README.md`** (Deutsch): benötigte Daten, ein vollständiges Beispiel für `ja2.json` mit Beispielpfaden, Startbefehl, Aufruf des Selbsttests, Stand der Etappe.
- [ ] **Step 4: Gesamtabnahme.** Voller Build ohne neue Warnungen, alle Rust- und Unit-Tests, alle Selbsttests aus Task 5. Ergebnis mit Befehl und Ausgabe in den Abschlussbericht.
- [ ] **Step 5: Commit** `Document Unfinished Business progress and setup`.
- [ ] **Step 6: Sichtprüfung durch yoshi5534.** Befehl aus der README nennen. Prüfliste: neues Spiel ohne Arulco-Intro, Söldner anheuern, Zeit laufen lassen, Trupp steht neben dem Wrack in H7 und lässt sich bewegen, speichern und laden.
