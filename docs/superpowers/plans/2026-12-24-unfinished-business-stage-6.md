# Unfinished Business, Etappe 6 (iPad) – Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Die iPad-Version des UB-Branchs startet mit `Data-UB` neben `Data` wahlweise Jagged Alliance 2 oder Unfinished Business, ein Neustart mit geladenem Spielstand klappt in beiden Spielen, JA2 läuft daneben unverändert, und jeder UB-eigene Bildschirm lässt sich allein mit dem Finger bedienen. Der UB-Branch baut die IPA mit JA2 und UB, sobald ein macOS-Runner frei ist.

**Architecture:** Eine reine Entscheidungsfunktion `UB::ChooseStart` und `UB::ApplyStartChoice` (in `UB_Startup`, auf allen Plattformen übersetzt und unter Linux getestet) entscheidet anhand von „UB-Ordner vorhanden“ und „Mod schon in ja2.json“, ob gefragt wird; die Frage ist eine SDL-Meldung mit zwei Knöpfen, die nur unter `SDL_PLATFORM_IOS` in `SGP.cc` aufgerufen wird und vor dem Bau des Content-Managers die Mod in die `EngineOptions` schiebt. Rust bekommt eine gemeinsame Funktion für den UB-Ordner (VFS und C-API benutzen dieselbe). Die Selbsttests bekommen einen Touch-Modus (`SELFTEST_TOUCH=1`), in dem jede Eingabe ein künstlicher Fingertipp ist und Tastendrücke den Test scheitern lassen; damit laufen die vorhandenen Tests der UB-Bildschirme ein zweites Mal. Ein Selbsttest über vier Prozesse prüft den Neustart mit Spielständen beider Spiele im gemeinsamen Ordner. Kein neuer Spielstandzustand.

**Tech Stack:** C++20, Rust (cargo test), SDL3 (`SDL_ShowMessageBox`), GoogleTest, Selbsttests, GitHub Actions

**Spec:** `docs/superpowers/specs/2026-12-13-unfinished-business-design.md` (Abschnitt 1 „Aktivierung und Daten“, Abschnitt 6 „Videos“, Abschnitt 7 „iPad“, Etappentabelle Zeile 6); Nutzerentscheidung vom 22. Dezember 2026 (Merge `ios-port` → UB-Branch, erledigt in 25ecae1a6); offene Punkte in `docs/unfinished-business/naechste-schritte.md` („Offene Punkte aus 5g“: Hauptmenü auf iOS; „Vor dem Push“: iOS-Build) und `progress.md` („Etappe 3d“, Bekannte Grenzen „iOS“).

**Vorlage im Repo:** `src/sgp/SGP.cc` (`ShowFatalErrorDialog`, `main`), `rust/stracciatella/src/config/engine_options.rs` (`apply_ios_defaults`, `MissingGameData`), `rust/stracciatella/src/vfs/mod.rs` (`add_unfinished_business_layers`, `UB_DEFAULT_DIR`), `rust/stracciatella_c_api/src/c/config.rs` (`EngineOptions_pushMod`, `EngineOptions_isModEnabled`), `src/game/SelfTest_EndGame.cc` (`TapButton`, `TapTalkingFace`, `TapCredits`), `src/game/Tactical/Touch_UI.cc` (`TacticalTouchActionBar`), `src/game/SaveLoadGame.cc` (`GetLoadRefusal`, `UBQuickSave`/`UBAuto`), `tools/selftest.sh` (Fall `ubsave-refused`), `.github/workflows/ios.yml`.

## Global Constraints

- Ohne aktive UB-Mod bleibt JA2 unverändert.
- UB nur über `UB::IsActive()`/`UB::IsEnabledIn()`.
- Spielstände ab Version 11 bleiben lesbar (Migration, nie Ablehnung älterer ≥11); neue ub.*-Schlüssel mit Standardwerten.
- Zahlen 1:1 aus UB; offensichtliche Fehler des Originals beheben und in progress.md dokumentieren.
- Keine Originaltexte im Repo (Strings aus den UB-Daten laden), keine persönlichen Pfade in Docs.
- Tabs.
- Commits als yoshi5534 <yoshi5534@users.noreply.github.com> mit Trailer "Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>".
- Vor iOS-relevantem Code: -Werror=narrowing.
- ios-port bleibt ohne UB.
- Keine Originaldaten, umgewandelten Videos oder Originaltexte im Repo, in der IPA oder in Testdaten.
- Branch `feature/unfinished-business`, kein Upstream-PR, Push nach Abschluss. Die Abnahme hängt nicht an der CI (macOS-Runner seit einem Tag ohne Kapazität): Linux-Build, `-Werror=narrowing` für jede geänderte C++-Datei (Befehl aus `$BUILD/compile_commands.json`, clang auf iOS lehnt Verengung in geschweiften Klammern ab), `cargo test --workspace`, Unit-Tests und Selbsttests ohne Fenster. Kein clang und kein Rust-Ziel für iOS lokal: neuer Rust-Code ohne `#[cfg(target_os = "ios")]`, neuer C++-Code auf allen Plattformen übersetzt, unter `SDL_PLATFORM_IOS` nur der Aufruf.
- Ein Fehler, der auch reines JA2 oder die iPad-Version ohne UB trifft (etwa ein JA2-Knopf, der auf einen Fingertipp nicht reagiert), wird zuerst auf `ios-port` behoben (Worktree `../ja2-stracciatella`, relativ zum UB-Worktree; eigener Commit mit `-Werror=narrowing`), dann `git merge ios-port` in den UB-Branch, und in progress.md unter „Fehler von JA2, hier behoben“ eingetragen. Fehler in UB-Code (etwa im MPEG-Weg des Intro-Bildschirms) werden auf dem UB-Branch behoben.
- Selbsttests: `tools/selftest.sh <build> <ja2-dir> <ub-data|-> <test>`. Sprüche werden übersprungen (`QuietFaces()`), Wartezeiten laufen mit Fristen auf `GetJA2Clock()`, nicht mit Bildzählern; die Dialogwarteschlange wird nie gewaltsam geleert. Nie einen Spruch für einen Söldner ohne Gesicht oder einen, der nicht sprechen kann, in die Warteschlange stellen.
- Jeder Task schreibt offene Punkte, Abweichungen und Grenzen in die Übertragsliste `../../work/6-uebertrag.md` (außerhalb des Repos, relativ zum Worktree); Task 5 überträgt sie in die Docs.

## Entscheidungen

1. **Wann gefragt wird:** `ChooseStart(ub_data_dir_found, ub_mod_in_settings)`: Ordner da und Mod nicht in ja2.json → fragen; Mod in ja2.json → UB ohne Frage (wie auf dem Desktop, fehlende Daten melden sich wie bisher); kein Ordner und keine Mod → JA2 ohne Frage, nichts ändert sich. Gefragt wird bei jedem Start, die Wahl wird nicht gespeichert und ja2.json nie geschrieben (die Spec sagt „fragt beim Start“). Die Mod gilt nur für diesen Lauf (`EngineOptions_pushMod` vor `new ModPackContentManager`).
2. **„Ordner vorhanden“** heißt: `unfinished_business_dir` aus ja2.json, sonst `Data-UB` im Spielordner (auf iOS `Documents`), Groß-/Kleinschreibung egal (`resolve_existing_components`), und es ist ein Ordner. Ob darin UB liegt (`campaigns/unfinished business/h7.dat`), prüft wie bisher erst das VFS; wählt der Spieler UB bei falschem Ordner, kommt die vorhandene zweisprachige Meldung „Unfinished Business data not found … / Keine Daten von Unfinished Business …“ im Fehlerdialog (`TerminationHandler` → `ShowFatalErrorDialog`). Beim nächsten Start kann er JA2 wählen.
3. **Die Frage:** `SDL_ShowMessageBox` mit Titel „JA2 Stracciatella“, eigenem Text in beiden Sprachen in einem Kasten wie die vorhandene Meldung zu fehlenden Daten (die ist ebenfalls zweisprachig, nicht nach Systemsprache): `"Which game do you want to play?\n\nWelches Spiel möchtest du spielen?"`. Knöpfe „Jagged Alliance 2“ (Kennung 0, Standard für Return und Escape) und „Unfinished Business“ (Kennung 1). Jede andere Antwort, auch ein Fehler von `SDL_ShowMessageBox`, ist JA2. Gefragt wird vor `SDL_Init` an der Stelle, an der `ShowFatalErrorDialog` heute schon vor `SDL_Init` erscheint. Ins Log: welche Wahl.
4. **Rust:** Eine Funktion `EngineOptions::unfinished_business_data_dir(&self) -> PathBuf` ersetzt die Pfadwahl in `add_unfinished_business_layers` (gleiches Verhalten, die Rust-Tests in `vfs/mod.rs` bleiben grün); die C-API bekommt `EngineOptions_hasUnfinishedBusinessDir`.
5. **Spielstände:** JA2 und UB teilen auf dem iPad den Ordner `Documents/Stracciatella/SavedGames`. Schnell- und Autospeicher sind schon getrennt (`UBQuickSave`, `UBAuto01`; seit Etappe 1), gewöhnliche Plätze teilen sich beide Spiele, und das jeweils andere Spiel lehnt einen Spielstand mit der vorhandenen Meldung ab (`GetLoadRefusal`, Ladebildschirm `DoScreenIndependantMessageBox`). Keine Kennzeichnung in der Liste (offen für den Nutzer, Übertragsliste).
6. **Touch-Modus der Selbsttests:** `SELFTEST_TOUCH=1 tools/selftest.sh …` setzt `JA2_SELFTEST_TOUCH=1`. Dann: `PressKey` lässt den Test scheitern („touch only: the test pressed key …“), jede Eingabe der geprüften Stellen ist ein Fingertipp über `FingerDown`/`FingerUp` (touchID 1, fingerID 1) in die Mitte des Knopfs oder der Fläche, direkte Aufrufe von Rückrufen (`ButtonCallback`, `ClickCallback`) und `gMsgBox.bHandled = …` werden dort durch Tipps ersetzt. Ohne `SELFTEST_TOUCH` verhalten sich alle Tests wie heute. Prüfungen, die nur Tasten betreffen (Strg+L im Abspann, Tasten während des Absturzes), laufen im Touch-Modus nicht; an ihrer Stelle prüft der Touch-Modus die Tipps auf die Touch-Leiste (Entscheidung 7). `QuietFaces()` bleibt auch im Touch-Modus: Ein Spruch endet von selbst, Tippen kürzt ihn nur (ein Tipp aufs Gesicht ist in `ending` schon geprüft).
7. **UB-eigene Bildschirme und ihr Touch-Weg** (Spec: „Geprüft werden nur UB-eigene Bildschirme“):

   | Bildschirm | Test | Touch-Weg | Erwartung |
   |---|---|---|---|
   | Hauptmenü von UB | `mainmenu` | Tipp auf „New Game“ (`iMenuButtons`) | Optionen für ein neues Spiel erscheinen |
   | Absturzvideo | `helicrash` | Tipp auf den Intro-Bildschirm nach 700 ms statt SPACE | Video endet |
   | Absturz, Aufstehen | `crashscene` | Tipps ins Sichtfeld und auf Speichern/Laden der Touch-Leiste, solange jemand liegt | nichts passiert, kein Spielstand, kein anderer Bildschirm |
   | Jerrys Meldung (Antenne) | `crashscene`, `Land()` | Tipp auf OK | Meldung zu, Jerrys Gespräch folgt |
   | Jerry auf der Karte | `jerrymap` | Laptop mit Tipp auf den Ausschalter verlassen; Speichern/Laden über `SelfTest::Save/Load` statt Alt+S/L (nicht Gegenstand der Prüfung) | wie heute |
   | Kaputter Laptop, Sender bei Betty | `laptopquest` | Tipp auf OK (Karte und Handelsbildschirm), Laptop über den Ausschalter verlassen | wie heute |
   | Gebühr, „kann nicht zahlen“ (Biggens) | `recruit` | Tipp auf Ja/Nein/OK, Gesprächsmenü und Untertitel per Tipp (`SkipLine`, `ClickTalkMenu`) | Boxen nacheinander, Antworten wie heute |
   | Tex, Manuel | `tex`, `recruit` | Gesprächsmenü per Tipp | wie heute |
   | „Jemand anderes im Sektor“ | `quotes` | Tipp auf OK | wie heute |
   | Morris' Notiz | `morris` | Tipp auf OK | Schaltpult offen |
   | Schaltpult, Raketenschalter | `controlpanel`, `missileswitch` | Tipp auf Ja | Ende beginnt |
   | Abschied, Laptop am Ende, NOLAPTOP-Abspann | `ending` | Tipps wie in 5f (Gesicht, Mail-Hinweis, Ausschalter, Abspann) | wie heute |
   | Ablehnung eines fremden Spielstands | `restart` (Task 3) | Tipp auf den Platz, Tipp auf OK der Meldung | Meldung zu, Ladebildschirm bleibt |
   | Ladebilder der Treppen | `complexwalk` | keine Eingabe | nur Anzeige, nicht im Touch-Lauf |

8. **Neustart:** Ein Fall `restart` in `tools/selftest.sh` startet vier Prozesse mit demselben `HOME` (wie das iPad: ein Spielordner, ein Speicherordner): (1) JA2 `restart-save`, (2) UB `restart-save`, (3) JA2 `restart-load`, (4) UB `restart-load`. Auch die JA2-Läufe tragen `unfinished_business_dir` in ja2.json (das entspricht einem `Data-UB` neben `Data`, das JA2 ohne Mod nicht anfasst). Ohne Touch-Modus lädt `restart-load` mit `SelfTest::Load`, mit Touch-Modus über das Hauptmenü („Load Game“), den Platz und den Knopf zum Laden, wie der Spieler auf dem iPad.
9. **Hauptmenü auf iOS (offener Punkt aus 5g):** `ios-port` hat keine eigene Anordnung des Hauptmenüs; das iPad läuft mit der Auflösung aus ja2.json (Standard 640×480) im Vollbild, das UB-Bild füllt sie wie das JA2-Bild. Bei größerer Auflösung sitzt es wie das JA2-Bild zentriert. Kein Code, Punkt in Task 5 schließen.
10. **CI:** Nur die Kopie von `.github/workflows/ios.yml` im UB-Branch baut zusätzlich bei Pushes auf `feature/unfinished-business`; Name des Artefakts bleibt, die Läufe unterscheidet der Branch. `ios-port` bekommt diese Zeile nicht. Die IPA enthält `mods/unfinished-business` (nur eigene JSON/Lua-Dateien, `copy_assets_dir_to_ja2_binary_after_build("mods")`) und `unittests` (eigener Testclip); Task 4 prüft das am Linux-Build.
11. **`STATE_VERSION` bleibt 15, Mod bleibt 0.15.0:** kein neuer Schlüssel, kein neuer Zustand.

## Review Focus

1. **`Data-UB` da, Spieler wählt JA2:** JA2 genau wie ohne `Data-UB` (keine UB-Ebene, Mod-Liste leer, JA2-Spielstände laden). Test: Unit-Test `UBStartup.AnswerJA2KeepsModsEmpty` (Task 1), JA2-Läufe in `restart` mit `unfinished_business_dir` (Task 3).
2. **`Data-UB` leer oder falsch, Spieler wählt UB:** verständliche zweisprachige Meldung, kein Hängen, kein Absturz ohne Text. Test: Fall `ub-data-missing` in `tools/selftest.sh` (Task 1).
3. **`Data-UB` ohne umgewandelte Videos:** Spiel startet, Absturz und Ende ohne Video. Test: `ending-missing` und `helicrash` mit kaputtem Video im Abnahmelauf (Task 5), Hinweis in der iPad-Anleitung (Task 4).
4. **Zwei Boxen hintereinander per Tipp** (Gebühr, dann „kann nicht zahlen“; Antenne während eines Spruchs): Der Tipp schließt die obere, die nächste folgt, kein Tipp geht durch die Box auf das Sichtfeld. Test: `recruit` und `crashscene` im Touch-Modus (Task 2).
5. **Schnellspeichern per Touch-Leiste in UB** überschreibt den `QuickSave` von JA2 nicht, Schnellladen lädt den eigenen. Test: `restart` (Task 3).

---

### Task 1: Startfrage auf iOS

**Files:**
- Modify: `rust/stracciatella/src/config/engine_options.rs` (Funktion und Tests), `rust/stracciatella/src/vfs/mod.rs` (`add_unfinished_business_layers` benutzt sie), `rust/stracciatella_c_api/src/c/config.rs`, `rust/stracciatella_c_api/stracciatella.h` (falls im Repo, von cbindgen erzeugt)
- Create: `src/game/UnfinishedBusiness/UB_Startup.{h,cc}`, `UB_Startup_unittest.cc` (CMakeLists ergänzen)
- Modify: `src/game/UnfinishedBusiness/UnfinishedBusiness.{h,cc}` (`UB_MOD_ID` als `UB::MOD_ID` in den Header), `src/sgp/SGP.cc`, `tools/selftest.sh` (Fall `ub-data-missing`)

**Interfaces:**
- Produces (Rust): `impl EngineOptions { pub fn unfinished_business_data_dir(&self) -> PathBuf }` – `unfinished_business_dir`, wenn nicht leer (aufgelöst), sonst `Data-UB` in `vanilla_game_dir` (aufgelöst, Schreibung egal). C-API: `pub extern "C" fn EngineOptions_hasUnfinishedBusinessDir(ptr: *const EngineOptions) -> bool` (`is_dir()`).
- Produces (`UB_Startup.h`, Namensraum `UB`):
  - `enum class StartChoice { JaggedAlliance2, UnfinishedBusiness, Ask };` `StartChoice ChooseStart(bool ub_data_dir_found, bool ub_mod_in_settings);`
  - `enum class Campaign { JaggedAlliance2, UnfinishedBusiness };` `constexpr int ASK_BUTTON_JA2 = 0, ASK_BUTTON_UB = 1;` `Campaign CampaignForButton(int button_id);`
  - `extern char const START_QUESTION[];` (Entscheidung 3)
  - `using AskCampaign = Campaign (*)();` `Campaign ApplyStartChoice(EngineOptions* params, AskCampaign ask);` – liest Ordner und Mod aus `params`, fragt nur bei `Ask`, schiebt `MOD_ID` nur bei gewählter UB und nur, wenn sie noch nicht drin ist, loggt die Wahl.
  - `Campaign AskCampaignWithMessageBox();` – `SDL_ShowMessageBox`, auf allen Plattformen übersetzt.
- `UnfinishedBusiness.h`: `constexpr char MOD_ID[] = "unfinished-business";`

- [x] **Step 1: Failing Rust-Tests** in `engine_options.rs`: `ub_data_dir_defaults_to_data_ub_in_game_dir` (Ordner `Data-UB` angelegt → Pfad endet auf `Data-UB`, `is_dir()`), `ub_data_dir_ignores_case` (`data-ub` angelegt → gefunden), `ub_data_dir_option_wins` (`unfinished_business_dir` gesetzt → dieser Pfad), `ub_data_dir_missing` (nichts angelegt → `!is_dir()`).
- [x] **Step 2: Lauf** `cargo test --workspace ub_data_dir` → FAIL (Funktion fehlt).
- [x] **Step 3: Umsetzen** (Entscheidung 4), dann `cargo test --workspace` grün, einschließlich der vorhandenen VFS-Tests `ub_layer_*` und `ub_dir_option_should_win_over_default`.
- [x] **Step 4: Failing Unit-Tests `UBStartup.*`:** `ChooseStart(false, false) == JaggedAlliance2`, `(false, true) == UnfinishedBusiness`, `(true, true) == UnfinishedBusiness`, `(true, false) == Ask`; `CampaignForButton(1) == UnfinishedBusiness`, `(0)` und `(-1) == JaggedAlliance2`; `ApplyStartChoice` mit `EngineOptions_default()`, Spielordner = `TempDir_create()`: ohne `Data-UB` → JA2, Frage nie gestellt (Zähler 0), `EngineOptions_getModsLength == 0`; mit `Data-UB` und Antwort UB → UB, einmal gefragt, `EngineOptions_isModEnabled(MOD_ID)`; `AnswerJA2KeepsModsEmpty`: mit `Data-UB`, Antwort JA2 → Mods leer; Mod schon gesetzt → nicht gefragt, Länge bleibt 1.
- [x] **Step 5: Lauf** `$BUILD/ja2 -unittests --gtest_filter='UBStartup.*'` → FAIL.
- [x] **Step 6: Umsetzen** (Entscheidungen 1-3). In `SGP.cc` direkt nach der Prüfung `params == NULL`: `#ifdef SDL_PLATFORM_IOS` `UB::ApplyStartChoice(params.get(), UB::AskCampaignWithMessageBox);` `#endif`. Sonst nichts in `SGP.cc`.
- [x] **Step 7: Failing Fall `ub-data-missing`** in `tools/selftest.sh`: ja2.json mit Mod und `unfinished_business_dir` auf einen leeren Ordner im temporären `HOME`, Test `boot`; bestanden, wenn das Spiel mit Code ≠ 0 und ohne Zeitüberschreitung endet und Ausgabe oder `ja2.log` beide Hälften enthalten („Unfinished Business data not found“ und „Keine Daten von Unfinished Business“). Läuft ohne UB-Daten (`-` erlaubt).
- [x] **Step 8: Grün:** `UBStartup.*`, alle Unit-Tests, `cargo test --workspace`, `ub-data-missing`, `boot` und `newgame` mit und ohne UB; `SGP.cc`, `UB_Startup.cc`, `UnfinishedBusiness.cc` mit `-Werror=narrowing`.
- [x] **Step 9: Commit** `Ask on iOS whether to play Jagged Alliance 2 or Unfinished Business`.

### Task 2: Touch-Modus der Selbsttests, UB-Bildschirme per Fingertipp

**Files:**
- Modify: `src/game/SelfTest_Helpers.{h,cc}`, `src/game/SelfTest_Game.cc` (`PressKey`, `Land`, `SkipLine`, `ClickTalkMenu`), `src/game/SelfTest_EndGame.cc` (Tipp-Hilfen hinaus), `src/game/SelfTest.cc` (`mainmenu`), `SelfTest_CrashScene.cc`, `SelfTest_JerryMap.cc`, `SelfTest_LaptopQuest.cc`, `SelfTest_Recruit.cc`, `SelfTest_Tex.cc`, `SelfTest_Quotes.cc`, `SelfTest_Ending.cc`, `tools/selftest.sh` (`SELFTEST_TOUCH`), `docs/unfinished-business/README.md` (Abschnitt Selbsttest)
- Modify, nur wenn ein Tipp nicht wirkt: der betroffene Bildschirm (UB-Code hier, JA2-Code zuerst auf `ios-port`, Global Constraints)

**Interfaces:**
- Produces (`SelfTest_Helpers.h`, Namensraum `SelfTest`):
  - `bool IsTouchOnly();` – `JA2_SELFTEST_TOUCH` ist `1`.
  - `void Tap(INT16 x, INT16 y);` – `FingerDown`+`FingerUp`, touchID 1, fingerID 1.
  - `void TapButton(GUI_BUTTON const&);` `void TapRegion(MOUSE_REGION const&);` – Mitte.
  - `void TapBoxButton(MessageBoxReturnValue answer);` – `MSG_BOX_RETURN_OK` → `gMsgBox.uiOKButton`, `YES` → `uiYESButton`, `NO` → `uiNOButton`; scheitert, wenn die Box den Knopf nicht hat.
  - `void TapTalkingFace();` `void TapCredits();` – aus `SelfTest_EndGame.cc` verschoben, unverändert.
  - `GUI_BUTTON* ButtonWithText(ST::string const&);` – aus `SelfTest_EndGame.cc` verschoben.

- [x] **Step 1: Hilfen verschieben und anlegen**, `ending` mit UB unverändert grün (reiner Umbau).
- [x] **Step 2: Touch-Modus:** `tools/selftest.sh` reicht `SELFTEST_TOUCH=1` als `JA2_SELFTEST_TOUCH=1` durch und schreibt „touch only“ in die Ausgabe; `PressKey` scheitert im Touch-Modus; `SkipLine` und `ClickTalkMenu` tippen im Touch-Modus (`TapRegion`), sonst wie heute; `Land()` tippt im Touch-Modus OK der Antennen-Meldung und auf den Intro-Bildschirm statt SPACE.
- [x] **Step 3: Failing Touch-Läufe:** `SELFTEST_TOUCH=1` mit UB für jede Zeile der Tabelle in Entscheidung 7 (`mainmenu`, `helicrash`, `crashscene`, `jerrymap`, `laptopquest`, `recruit`, `tex`, `quotes`, `morris`, `controlpanel`, `missileswitch`, `ending`). Jeder Lauf scheitert zuerst an einem `PressKey` oder einer fehlenden Prüfung; Ergebnis je Test in die Übertragsliste.
- [x] **Step 4: Stellen umstellen:** an jeder Stelle, an der diese Tests eine Box schließen, den Laptop verlassen, ein Video überspringen oder einen Knopf drücken: `if (IsTouchOnly()) <Tipp>; else <wie heute>;`. Neu im Touch-Modus: `mainmenu` tippt „New Game“ und erwartet `GAME_INIT_OPTIONS_SCREEN`; `crashscene` tippt statt M/Alt+S/Alt+L/O ins Sichtfeld und auf Speichern/Laden der Touch-Leiste (Lage wie in `TacticalTouchActionBar`: oben links im Sichtfeld, Speichern oben, Laden darunter) und prüft dieselben Erwartungen (kein anderer Bildschirm, keine Datei `UBQuickSave.sav`). Tastenprüfungen (Strg+L in `ending`) hinter `if (!IsTouchOnly())`.
- [x] **Step 5: Wirkt ein Tipp nicht**, Ursache finden (superpowers:systematic-debugging), beheben wie in den Global Constraints, Test dazu im betroffenen Selbsttest. Liegt es am MPEG-Weg des Intro-Bildschirms (`BackgroundRegionCallback` nur für Smacker), ist es UB-Code.
- [x] **Step 6: Grün:** jeder Test aus Step 3 mit UB im Touch-Modus und ohne Touch-Modus, dazu ohne UB (`-`) `mainmenu`, `newgame`, `ending`, `recruit`, `quotes`; geänderte Dateien mit `-Werror=narrowing`. README: `SELFTEST_TOUCH=1` und die Liste der Touch-Läufe.
- [x] **Step 7: Commit** `Check the screens of Unfinished Business by touch alone` (eine Behebung in UB-Code als eigener Commit davor, eine JA2-Behebung als Merge von `ios-port`).

### Task 3: Neustart mit Spielständen beider Spiele

**Files:**
- Create: `src/game/SelfTest_Restart.{h,cc}` (CMakeLists, Einträge `restart-save`, `restart-load` in `SelfTest.cc`)
- Modify: `tools/selftest.sh` (Fall `restart`), `docs/unfinished-business/README.md` (Testliste)

**Interfaces:**
- Consumes: `SelfTest::IsTouchOnly`, `Tap`, `TapButton`, `TapBoxButton`, `ButtonWithText` (Task 2); `SelfTest::Save/Load`, `Land`, `CheckArrival`, `CheckMainQuest` (bisher in `SelfTest.cc`; falls nötig in `SelfTest_Game.h` freigeben), `gOnMessageBox`.
- Produces (`SelfTest_Restart.h`): `bool RestartSaveStep();` `bool RestartLoadStep();` – Name des eigenen Spielstands `restart-ub` mit UB, sonst `restart-ja2`; der des anderen Spiels entsprechend.

- [x] **Step 1: Failing Fall `restart`** in `tools/selftest.sh` (Entscheidung 8): vier Läufe mit einem `HOME`, je ja2.json mit oder ohne Mod, beide mit `unfinished_business_dir`; braucht UB-Daten (sonst 77). Nach Lauf 1 und 2 liegen `restart-ja2.sav`, `restart-ub.sav`, `QuickSave.sav` und `UBQuickSave.sav` in `SavedGames` (Prüfung im Skript).
- [x] **Step 2: `restart-save`:** neues Spiel, `HireMercs(0, NUM_HIRED)`, `Land()`, eigenen Spielstand speichern; dann in der Taktik Speichern der Touch-Leiste antippen → mit UB `UBQuickSave.sav` neu, `QuickSave.sav` unverändert (Zeit und Größe von vorher, falls da), ohne UB umgekehrt. Mit UB: `ub.version` 15.
- [x] **Step 3: `restart-load`:** frischer Prozess im Hauptmenü. Erst den Spielstand des anderen Spiels laden → abgelehnt mit dem Text aus `GetLoadRefusal` („This game was saved in Unfinished Business and cannot be loaded in Jagged Alliance 2.“ bzw. „…in Jagged Alliance 2 and cannot be loaded in Unfinished Business.“), im Touch-Modus über den Ladebildschirm mit Tipp auf OK, das Spiel bleibt im Ladebildschirm/Hauptmenü. Dann den eigenen laden → Taktik oder Karte, `UB::IsActive()` wie beim Speichern, `CheckArrival()`, mit UB `CheckMainQuest()`, kein Intro-Bildschirm, `!UB::IsCrashSceneRunning()`; eine Spielstunde vergeht (Frist auf `GetJA2Clock()`), Speichern als `restart-<spiel>-2` gelingt. Danach Laden der Touch-Leiste antippen, Ja tippen → der eigene Schnellspeicher lädt (mit UB `UBQuickSave`).
- [x] **Step 4: Lauf bestätigt das Fehlschlagen, dann umsetzen.** Stellt sich heraus, dass das Laden über den Ladebildschirm oder ein Tipp auf einen Platz in JA2-Code nicht geht: wie Task 2 Step 5.
- [x] **Step 5: Grün:** `restart` und `SELFTEST_TOUCH=1 … restart`, dazu `ubsave-refused`, `saveload`, `saveload-prelanding`, `migration` mit und ohne UB; geänderte Dateien mit `-Werror=narrowing`.
- [x] **Step 6: Commit** `Test a restart with saves of both games`.

### Task 4: iOS-Workflow und iPad-Anleitung

**Files:**
- Modify: `.github/workflows/ios.yml` (nur im UB-Branch), `docs/unfinished-business/README.md` (neuer Abschnitt „Auf dem iPad“, Absatz „Für das iPad (später, Etappe 6)“ in „Einrichten“ ersetzen)

- [x] **Step 1: Workflow:** unter `push.branches` `feature/unfinished-business` zu `ios-port` dazu; im Kopfkommentar ein Satz: auf diesem Branch enthält die IPA auch Unfinished Business, dessen Daten wie `Data` als `Data-UB` in den Ordner der App kommen. Sonst nichts. `git diff ios-port -- .github/workflows/ios.yml` zeigt genau diese Zeilen.
- [x] **Step 2: Inhalt der IPA am Linux-Build prüfen:** `diff -r assets/mods/unfinished-business $BUILD/mods/unfinished-business` leer; `git ls-files assets/mods/unfinished-business assets/unittests` enthält keine Datei aus den UB- oder JA2-Daten (keine `.slf`, `.sti`, `.edt`, `.dat`, `.bik`, `.mpg` außer dem eigenen Testclip). Ergebnis in die Übertragsliste.
- [x] **Step 3: README „Auf dem iPad“:** IPA aus dem Lauf des Workflows auf `feature/unfinished-business` (bei freiem Runner von Hand: `gh workflow run ios.yml --ref feature/unfinished-business`, Runner wählbar), installieren wie bei `ios-port`; Videos vorher am Rechner umwandeln (Einrichten, Schritt 3, `tools/ub-convert-videos.sh`, Ergebnis `intro/intro.mpg` und `intro/missileending.mpg` im UB-Datenordner; mit `--out` umgewandelte Videos als Ordner `intro` in den UB-Datenordner legen); den UB-Datenordner (der mit `MAPS.SLF`) samt `intro` in der Dateien-App als `Data-UB` neben `Data` in den Ordner der App kopieren; beim Start „Jagged Alliance 2“ oder „Unfinished Business“ wählen, ohne `Data-UB` keine Frage; fehlen die Videos, läuft das Spiel ohne sie; falscher Ordner → Meldung, beim nächsten Start JA2 wählen; Spielstände beider Spiele im selben Ordner, Schnell- und Autospeicher getrennt, das andere Spiel lehnt einen fremden Spielstand ab; UB hat keine eigene Touch-Bedienung, die UB-Bildschirme sind per Tipp geprüft (Liste aus Entscheidung 7). Sichtprüfung auf dem Gerät als Liste (Task 5 Step 4).
- [x] **Step 4: Commit** `Build the iPad version with Unfinished Business on its branch`.

### Task 5: Abnahme und Dokumentation

**Files:**
- Modify: `docs/unfinished-business/progress.md` (neuer Abschnitt „Etappe 6: iPad“ über „Etappe 5g“, Bekannte Grenzen), `docs/unfinished-business/naechste-schritte.md`, `docs/unfinished-business/README.md` (Stand)

**Interfaces:**
- Consumes: alles aus Task 1-4, die Übertragsliste.

- [x] **Step 1: Prüfen statt Version erhöhen** (Entscheidung 11): `git diff 25ecae1a6 -- src/game` zeigt keinen neuen `ub.*`-Schlüssel und nichts Neues im Spielstand; `migration` grün.
- [x] **Step 2: Gesamtabnahme unter Linux:** voller Build ohne neue Warnungen, jede seit 25ecae1a6 geänderte C++-Datei mit `-Werror=narrowing`, `cargo test --workspace`, alle Unit-Tests, alle Selbsttests aus der README-Liste mit und ohne UB, die Touch-Läufe aus Task 2, `restart` mit und ohne Touch-Modus, `ub-data-missing`, `ending-missing`, `helicrash`; ein vorhandener JA2-Spielstand lädt (`load`). Seltene Fehlschläge (`firstbattle`) wie in 5g behandeln: Protokoll, Grund, nicht die Frist erhöhen.
- [x] **Step 3: IPA, falls ein Runner frei ist:** `gh workflow run ios.yml --ref feature/unfinished-business` (oder der Push startet ihn), Lauf beobachten, Exit-Code prüfen, nicht nur „completed“; nach 15 Minuten ohne Runner abbrechen und mit `-f runner=macos-15-intel` versuchen. Ergebnis (Lauf, Artefakt oder „kein Runner“) in progress.md. Ein clang-Fehler wird behoben (UB-Code hier, JA2-Code auf `ios-port`) und der Lauf wiederholt. Bleibt kein Runner frei, ist das kein Abbruchgrund, der Bau steht dann als offener Punkt in `naechste-schritte.md`.
- [x] **Step 4: progress.md „Etappe 6: iPad“:** Startfrage (Entscheidungen 1-3, Grenze: Ordner nur auf Vorhandensein geprüft), Rust-Funktion, Spielstände (Entscheidung 5), Touch-Modus und Tabelle aus Entscheidung 7 mit Ergebnis je Zeile, Neustart-Test, CI-Stand, Behebungen aus Task 2/3 (UB-Code mit Commit; JA2-Fehler unter „Fehler von JA2, hier behoben“ mit Commit auf `ios-port`), Punkte der Übertragsliste. Bekannte Grenze „iOS: pl_mpeg mit clang“ aus 3d: erledigt, wenn die IPA gebaut hat, sonst bleibt sie. Hauptmenü auf iOS (Entscheidung 9) geschlossen.
- [x] **Step 5: naechste-schritte.md:** Etappe 6 umgesetzt (Linux-Abnahme), Überblick-Zeile 3d; als Nächstes 5h (Durchspielen unter Linux) und die Prüfung auf dem iPad durch den Nutzer: IPA installieren, `Data-UB` mit Videos kopieren, Start ohne und mit `Data-UB`, UB wählen, neues Spiel bis H7, speichern, App beenden, neu starten, UB wählen, laden, weiterspielen, Videos ansehen, die Bildschirme aus Entscheidung 7 mit dem Finger, dann JA2 wählen und einen JA2-Spielstand laden. Offener Punkt „Hauptmenü auf iOS“ und „iOS-Build in der CI“ abhaken oder mit Stand. **Fragen an den Nutzer** dazu: Wahl merken statt jedes Mal fragen? Spielstände in der Liste nach Spiel kennzeichnen? Die älteren Fragen (Zeile 0 des JA2-Abspanns, Pull Request für `MakeCivHostile`) bleiben.
- [x] **Step 6: README:** Stand-Absatz oben um Etappe 6 ergänzen, neue Tests (`ub-data-missing`, `restart`, `restart-save`, `restart-load`, Touch-Läufe) in der Testliste.
- [x] **Step 7: Commit** `Document stage 6 of Unfinished Business`, dann Push des UB-Branchs (und von `ios-port`, falls Task 2/3 dort etwas behoben hat).
