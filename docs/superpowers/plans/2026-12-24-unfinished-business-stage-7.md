# Unfinished Business, Etappe 7 (alle Plattformen) – Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Die ganze UB-Kampagne ist auf Linux, Windows, macOS (Desktop), Android und iOS spielbar: Auf dem Desktop wählt der Spieler im Launcher „Unfinished Business“ und den UB-Ordner, ohne `ja2.json` von Hand zu ändern. Auf Android tut er dasselbe im Android-Launcher. Der UB-Branch baut in der CI für Linux, Windows (mingw64) und Android, macOS nur auf Anfrage. Jede Plattform hat eine Anleitung und ist so weit geprüft, wie es ohne das Gerät geht.

**Architecture:** Spielcode und Datenebenen sind schon plattformneutral (VFS in Rust, Videos aus dem Speicher über `pl_mpeg` mit `PLM_NO_STDIO`, Touch-Code ohne Plattform-`#ifdef`, Mod in `assets/mods`, die alle Pakete und das APK mitnehmen). Neu sind: (1) reine Funktionen `UB::CampaignOfMods`/`UB::ModsForCampaign`/`UB::FindUBDataProblem` in `UB_Launcher.{h,cc}`, die der Spielbau (Unit-Tests) und der FLTK-Launcher übersetzen, dazu ein Feld „Game“ und ein UB-Ordner im Launcher; (2) im Android-Launcher (Kotlin) dieselben Regeln in `UnfinishedBusiness.kt` mit JUnit-Tests, `ja2.json` wird dort künftig ergänzt statt überschrieben; (3) ein eigener Workflow `ub-ci.yml` nur auf dem UB-Branch, der die unveränderten `.ci`-Skripte aufruft und zusätzlich Unit-Tests unter wine, Kotlin-Tests und eine Paketprüfung fährt. `github-ci.yml` bleibt unverändert (keine Konflikte beim Merge von `ios-port`). Kein neuer Spielstandzustand.

**Tech Stack:** C++20, Rust (cargo test, clippy, fmt mit `min-rust-version` 1.85.1), FLTK 1.3 (Launcher, `.fl` und erzeugte Dateien von Hand gleich halten, `fluid` ist lokal nicht da), Kotlin/Gradle (Android, nur in der CI), GoogleTest, Selbsttests, GitHub Actions, wine (nur in der CI)

**Spec:** `docs/superpowers/specs/2026-12-13-unfinished-business-design.md` (Abschnitt 1 „Aktivierung und Daten“, Abschnitt 6 „Videos“, Abschnitt 7 „iPad“; Nicht-Ziel „Android und Windows werden nicht getestet, dürfen aber nicht absichtlich kaputtgehen“ wird mit dieser Etappe aufgehoben: Ziel des Nutzers ist „das komplette Spiel auf allen Plattformen spielen“). Vorlage für Format und Bestand: `docs/superpowers/plans/2026-12-24-unfinished-business-stage-6.md` (`UB_Startup`, `EngineOptions::unfinished_business_data_dir`, `EngineOptions_hasUnfinishedBusinessDir`, `EngineOptions_getUnfinishedBusinessDataDir`, `EngineOptions_setUnfinishedBusinessDir`).

**Vorlage im Repo:** `src/launcher/Launcher.{h,cc}` (`writeJsonFile`, `initializeInputsFromDefaults`, `openGameDirectorySelector`, `startGame`, `checkIfRelativePathExists`), `src/launcher/StracciatellaLauncher.{fl,cc,h}`, `src/launcher/CMakeLists.txt` (übersetzt schon `src/sgp/FileMan.cc` mit), `src/game/UnfinishedBusiness/UB_Startup.{h,cc}`, `rust/stracciatella_c_api/src/c/config.rs`, `rust/stracciatella/src/config/ja2_json.rs`, `android/app/src/main/java/io/github/ja2stracciatella/{LauncherActivity,Ja2Json,ConfigurationModel,GameDir}.kt`, `ui/main/DataTabFragment.kt`, `res/layout/fragment_launcher_data_tab.xml`, `.github/workflows/{github-ci,ios}.yml`, `.ci/ci-{setup,build}.sh`, `CMakeLists.txt` (Zeilen 366/388: `assets/mods` in jedem Paket).

## Lokal vorhandene Werkzeuge (Stand 24. Dezember 2026)

| Werkzeug | Lokal | Folge |
|---|---|---|
| gcc 16, cmake 4.4, ninja, Rust 1.100 (nur `x86_64-unknown-linux-gnu`), clippy, rustfmt | ja | Linux-Build, Unit-, Selbst- und Rust-Tests wie bisher |
| clang 22 (`clang-22`, `clang++-22`) | ja (neu gegenüber Etappe 6) | Syntaxprüfung geänderter Dateien mit clang und ein Linux-Build mit clang; nähert die Compiler von macOS, iOS und Android-NDK an |
| mingw-w64, wine (nur `q4wine` als Oberfläche, kein `wine`) | nein | Windows nur in der CI |
| Android SDK/NDK, Gradle, `javac` (nur JRE 25) | nein; `adb` ja | Android nur in der CI; der Nutzer installiert das APK mit `adb` |
| FLTK-Entwicklerdateien | nein | Launcher lokal nur mit `-DLOCAL_FLTK_LIB=ON` (lädt FLTK beim Konfigurieren) in einem eigenen Build-Ordner |
| ffmpeg, python3, zip/unzip, 7z, bsdtar, gh | ja | Videoskript, Paketprüfung, CI-Steuerung |

Nichts davon wird ohne den Nutzer installiert (siehe „Fragen an den Nutzer“).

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
- Keine Originaldaten, umgewandelten Videos oder Originaltexte im Repo, in Paketen oder in Testdaten.
- Kotlin-Dateien mit 4 Leerzeichen wie die vorhandenen (Tabs gelten für C++, Shell, CMake, YAML nur wo die Datei sie schon nutzt; YAML immer mit Leerzeichen).
- Branch `feature/unfinished-business`, kein Upstream-PR, Push nach Abschluss jedes Tasks, der die CI braucht (Task 1, 3, 4, 5), sonst am Ende. Die Abnahme hängt nicht an macOS-Runnern (seit 23. Dezember 2026 keine Kapazität für den Fork).
- Ein Fehler, der auch reines JA2 trifft (etwa ein Compilerfehler in JA2-Code mit gcc 11 der CI, ein Android-Launcher, der Schlüssel aus `ja2.json` verliert), wird zuerst auf `ios-port` behoben (Worktree `../ja2-stracciatella`, relativ zum UB-Worktree; eigener Commit ohne UB-Bezug, `-Werror=narrowing`), dann `git merge ios-port` in den UB-Branch und in progress.md unter „Fehler von JA2, hier behoben“ eingetragen. UB-Code und `ub-ci.yml` bleiben auf dem UB-Branch.
- Selbsttests: `tools/selftest.sh <build> <ja2-dir> <ub-data|-> <test>` mit dem JA2-Ordner der Steam-Wildfire-Installation (`…/ja2_wildfire/JA2Classic/Game`) und den UB-Daten des Nutzers (Pfade wie in Etappe 6, nicht in Docs). Sprüche werden übersprungen (`QuietFaces()`), Wartezeiten mit Fristen auf `GetJA2Clock()`. Nie ein sichtbares Fenster öffnen (auch den Launcher nicht starten, nur `ja2-launcher -help`). `~/games/ja2-ub` und `~/.ja2` nie anfassen.
- Jeder Task schreibt offene Punkte, Abweichungen und Grenzen in die Übertragsliste `../../work/7-uebertrag.md` (außerhalb des Repos, relativ zum Worktree); Task 6 überträgt sie in die Docs.

## Entscheidungen

1. **Prüfstufen je Plattform** (gilt für Tasks und Abnahme):

   | Plattform | Lokal | CI (`ub-ci.yml`) | Nur auf dem Gerät (Nutzer) |
   |---|---|---|---|
   | Linux | Build gcc und clang-22, Unit-, Rust-, Selbsttests, Launcher-Build (`LOCAL_FLTK_LIB`), `-help` | Build ubuntu-22.04 (gcc 11, Rust 1.85.1), Unit-Tests, cargo test, fmt, clippy, AppImage-Prüfung | Launcher bedienen, Kampagne spielen |
   | Windows | nichts (kein mingw) | mingw64-Build, `ja2.exe -unittests` und `cargo test` unter wine, ZIP-Prüfung | ZIP entpacken, Launcher, UB wählen, spielen, Videos |
   | macOS | clang-22-Syntaxprüfung | nur auf Anfrage (`macos: true`), Build und Bundle | Bundle starten, Launcher, spielen |
   | Android | nichts (kein SDK/NDK) | APK (Debug, 4 ABIs), JUnit-Tests des Launchers, APK-Prüfung | `adb install`, Daten kopieren, UB wählen, spielen per Touch |
   | iOS | wie Etappe 6 | `ios.yml` von Hand | wie Etappe 6 |

2. **CI:** neue Datei `.github/workflows/ub-ci.yml`, nur auf dem UB-Branch. `on: push: branches: [feature/unfinished-business]` mit `paths-ignore: ['docs/**', '**/*.md']` und `workflow_dispatch` mit Eingaben `macos` (boolean, Standard `false`) und `mac_runner` (choice `macos-15`, `macos-15-intel`, `macos-latest`, `macos-14`; Standard `macos-15`). `concurrency: group: ub-ci-${{ github.ref }}, cancel-in-progress: true`. Jobs: `build` (Matrix `linux`/ubuntu-22.04, `linux-mingw64`/ubuntu-24.04, `android`/ubuntu-22.04, Schritte wie `ci-build` in `github-ci.yml` bis „Build and run tests“, ohne „Publish packages“), `lint` (nur ubuntu-latest, `cargo fmt --check` und `cargo clippy --all-targets --all-features -- -D warnings` mit `min-rust-version`), `mac` (`if: github.event_name == 'workflow_dispatch' && inputs.macos`, `runs-on: ${{ inputs.mac_runner }}`, `CI_TARGET=mac`). Zusätzliche Schritte stehen in Task 1, 3, 4. Die `.ci`-Skripte bleiben unverändert. Ein Lauf ohne Runner wird nach 15 Minuten mit `gh run cancel` abgebrochen.
3. **Desktop-Launcher:** Die Liste der Mods bleibt die einzige Quelle (sie schreibt `mods` in `ja2.json`). Neu auf dem Reiter „Play“ über den Knöpfen: `Fl_Choice* gameChoice` mit Beschriftung „Game:“ und den Einträgen „Jagged Alliance 2“ (Index 0) und „Unfinished Business“ (Index 1), `xywh {160 95 200 30}`, `align 5`. Auf dem Reiter „Data“ eine Gruppe `xywh {10 225 500 50}` mit `Fl_Input* ubDirectoryInput` (Beschriftung „Unfinished Business Directory (empty: Data-UB next to Data):“, `xywh {20 240 440 30}`, `align 5`) und `Fl_Button* browseUBDirectoryButton` (`@fileopen`, Tooltip „Choose the Unfinished Business data folder (the one with MAPS.SLF).“, `xywh {470 240 30 30}`); die unsichtbare Füllgruppe wandert auf `xywh {10 290 500 25}`. Auswahl von „Unfinished Business“ setzt `ModsForCampaign(mods, UnfinishedBusiness)`, „Jagged Alliance 2“ entfernt nur die UB-Mod; danach werden beide Mod-Listen neu gefüllt. Ein Ändern der Mod-Liste stellt `gameChoice` nach `CampaignOfMods`. `writeJsonFile` setzt zusätzlich `EngineOptions_setUnfinishedBusinessDir(ubDirectoryInput->value())`. `startGame`: ist UB gewählt und `FindUBDataProblem != None`, fragt `fl_choice` mit Titel „Unfinished Business“, Text `"Unfinished Business data not found in:\n{dir}\n\nChoose the folder with MAPS.SLF in the Data tab, or copy it as Data-UB next to Data."` und Knöpfen „Stop“ (0) und „Continue“ (1); nur „Continue“ startet. Das Spiel selbst fragt auf dem Desktop nie (nur iOS hat die Startfrage); ohne Launcher entscheidet `ja2.json` wie bisher.
4. **UB-Mod in der Reihenfolge:** `ModsForCampaign(…, UnfinishedBusiness)` setzt `unfinished-business` an den Anfang (niedrigste Priorität, andere Mods können darauf aufbauen), wenn sie fehlt; steht sie schon irgendwo, bleibt die Liste unverändert. `…JaggedAlliance2` entfernt jedes Vorkommen, die anderen behalten ihre Reihenfolge. Android benutzt dieselben Regeln.
5. **Windows:** keine neue Plattformweiche im Spielcode, solange die CI keinen Fehler zeigt. Prüfungen: Pfade mit Backslash und Leerzeichen in `unfinished_business_dir` (Rust-Test, unter wine), Case egal (NTFS), Videos aus dem Speicher (keine Dateinamen). Das Videoskript bleibt ein Bash-Skript; die Anleitung nennt drei Wege: WSL, Git for Windows mit `ffmpeg` (Bink-Decoder) und `python3` im `PATH`, oder Umwandeln an einem anderen Rechner mit `--out`. MSVC wird nicht gebaut (`appveyor.yml` läuft im Fork nicht), steht als Grenze in progress.md. Weil die Windows-Version ohne Konsole läuft, ist die Prüfung im Launcher (Entscheidung 3) der sichtbare Hinweis auf fehlende UB-Daten; die Anleitung nennt `ja2.log` im Ordner `JA2` (`%APPDATA%` bzw. Dokumente, wie `find_stracciatella_home`).
6. **Android:** Der Android-Launcher entscheidet, das Spiel fragt auf Android nicht (kein Aufruf von `UB::ApplyStartChoice` unter `__ANDROID__`; die Wahl bleibt in `ja2.json` gespeichert). Die Regel von `UB::ChooseStart` gilt sinngemäß für die Anzeige: Der Abschnitt „Unfinished Business“ im Reiter „Data“ erscheint, wenn ein UB-Ordner gefunden wird oder die Mod schon in `ja2.json` steht; sonst bleibt der Launcher wie heute. Der UB-Ordner ist `unfinished_business_dir`, sonst `Data-UB` (Schreibung egal) im Spielordner. Touch, Videos und Mod brauchen keinen Android-Code (Touch-Code ohne `#ifdef`, in Etappe 6 per Touch-Modus geprüft; Mod liegt über `srcDirs = ["../../assets"]` als `assets/mods/unfinished-business` im APK und wird über `ModPath::AndroidAssetPath` gelesen).
7. **macOS:** derselbe Launcher (FLTK aus Homebrew), das Bundle startet ihn (`ja2-startup.sh`) und enthält `mods`. Kein mac-eigener Code. Lokal ersetzt die clang-22-Prüfung den fehlenden Mac (Task 5).
8. **Paketprüfung:** `tools/check-package.sh <paket|ordner>` (Bash, Tabs) listet den Inhalt (`.zip`/`.apk` mit `unzip -Z1`, `.AppImage` mit `--appimage-extract` in einen temporären Ordner, Ordner mit `find`) und scheitert (Code 1), wenn `mods/unfinished-business/manifest.json` fehlt, unter `mods/unfinished-business/` eine Datei nicht auf `.json` oder `.lua` endet, oder irgendwo eine Datei auf `.bik` endet oder `intro.mpg`/`missileending.mpg` heißt. Code 0 = in Ordnung, 2 = falscher Aufruf. Im APK liegen die Pfade unter `assets/`.
9. **`STATE_VERSION` bleibt 15, Mod bleibt 0.15.0:** kein neuer Schlüssel, kein neuer Zustand.

## Review Focus

1. **Spielwechsel im Launcher bei weiteren Mods:** Von UB zu JA2 und zurück verliert keine andere Mod, ändert ihre Reihenfolge nicht und doppelt die UB-Mod nicht. Test: `UBLauncher.ModsForCampaignKeepsOtherMods`, `UBLauncher.ModsForCampaignNoDuplicate` (Task 2), `UnfinishedBusinessTest.modsForKeepsOtherMods` (Task 4).
2. **UB gewählt, aber kein UB-Ordner oder einer ohne `MAPS.SLF`** (Windows ohne Konsole!): Warnung vor dem Start statt stillem Abbruch. Test: `UBLauncher.FindUBDataProblem*` (Task 2), `UnfinishedBusinessTest.dataDir*` (Task 4).
3. **Android-Launcher und vorhandene `ja2.json`:** Schlüssel, die der Launcher nicht kennt (`mods`, `unfinished_business_dir`, `brightness`, `fullscreen`), überstehen das Speichern. Test: `Ja2JsonFileTest.keepsUnknownKeys` (Task 4, auf `ios-port`).
4. **Windows-Pfad mit Backslash und Leerzeichen** in `unfinished_business_dir` (`C:\Games\Unfinished Business\Data`): bleibt beim Schreiben und Lesen gleich und wird gefunden. Test: `unfinished_business_dir_with_spaces_survives_write` (alle Plattformen) und `#[cfg(windows)] unfinished_business_dir_windows_path_is_found` (unter wine, Task 3).
5. **Paket ohne UB-Mod oder mit Originaldaten** (etwa eine versehentlich mitgepackte `intro.mpg`): CI scheitert. Test: Fall `check-package` in `tools/selftest.sh` mit drei selbst gebauten ZIPs (Task 1).

---

### Task 1: CI für den UB-Branch und Grundstand auf allen Compilern

**Files:**
- Create: `.github/workflows/ub-ci.yml`, `tools/check-package.sh`
- Modify: `tools/selftest.sh` (Fall `check-package`, braucht keine Spieldaten), `docs/unfinished-business/README.md` (Abschnitt „CI“)
- Modify, nur bei Fehlern: der betroffene Code (JA2-Code zuerst auf `ios-port`)

**Interfaces:**
- Produces: `tools/check-package.sh <paket|ordner>` → 0/1/2 (Entscheidung 8); Workflow `UB CI` mit Jobs `build` (Matrix-Namen `Linux`, `Linux mingw64`, `Android`), `lint`, `mac`; Artefakte `ub artifacts <Name>` mit dem Paket aus `ci-build/ja2-stracciatella_*`.

- [ ] **Step 1: Failing Fall `check-package`** in `tools/selftest.sh` (läuft mit `-` als UB-Ordner und ohne Build-Abhängigkeit außer dem Skript): baut im temporären `HOME` drei ZIPs – gut (`mods/unfinished-business/manifest.json`, `mods/unfinished-business/data/x.json`), ohne Mod, mit `intro/intro.mpg` – und erwartet 0, 1, 1. Lauf → FAIL (Skript fehlt).
- [ ] **Step 2: `tools/check-package.sh` umsetzen** (Entscheidung 8), Fall grün; zusätzlich lokal `tools/check-package.sh $BUILD` gegen den Build-Ordner (dort liegen `mods/` nach `copy_assets_dir_to_ja2_binary_after_build`) → 0.
- [ ] **Step 3: Lokaler Grundstand clang:** eigener Build-Ordner `../../build-ub-clang` (`CC=clang-22 CXX=clang++-22 cmake -G Ninja -DWITH_UNITTESTS=ON -DBUILD_LAUNCHER=OFF`), bauen, `./ja2 -unittests` grün, `cargo test --workspace` grün. Jeder clang-Fehler oder jede neue Warnung in UB-Code wird auf dem UB-Branch behoben, in JA2-Code auf `ios-port`. Ergebnis in die Übertragsliste.
- [ ] **Step 4: Lokal mit der Rust-Version der CI:** `cargo +1.85.1 build` geht nur, wenn die Toolchain schon da ist (`rustup toolchain list`); sonst nicht installieren, sondern dem `lint`-Job überlassen. Lokal `cargo fmt --all --check` und `cargo clippy --all-targets --all-features -- -D warnings` in `rust/` grün machen (UB-Rust-Code auf dem UB-Branch).
- [ ] **Step 5: `ub-ci.yml` schreiben** (Entscheidung 2). Nach „Build and run tests“ im Job `build`: Schritt „Check package“ `tools/check-package.sh ci-build/ja2-stracciatella_*` für alle drei Ziele (Android: das kopierte APK). Linux zusätzlich: die UB-Unit-Tests laufen in `ja2 -unittests` schon mit (ohne Originaldaten überspringen sie sich selbst).
- [ ] **Step 6: Push und erster Lauf:** `git push`, `gh run watch -R yoshi5534/ja2-stracciatella <id>`, Ergebnis je Job prüfen (Exit-Code, nicht nur „completed“). Erwartete Fehlerquellen und ihr Ort: gcc 11 auf ubuntu-22.04 (C++20-Bibliothek, etwa `std::ranges`, Designated Initializers), mingw (`Windows.h`-Makros wie `min`/`max`/`ERROR` gegen UB-Namen), NDK-clang mit 32-Bit-ABIs `armeabi-v7a`/`x86` (`size_t` gegen `UINT32`, Verengung), Rust 1.85.1 (neuere Sprachmittel wie let-chains). Jeder Fehler: Ursache (superpowers:systematic-debugging), Behebung am richtigen Ort (Global Constraints), lokal mit gcc und clang-22 gegenprüfen, Push, bis alle Jobs außer `mac` grün sind.
- [ ] **Step 7: README „CI“:** was `ub-ci.yml` baut und prüft, macOS nur über „Run workflow“ mit `macos` an, Artefakte, und dass `github-ci.yml` für `master`/`nightly` unverändert bleibt.
- [ ] **Step 8: Commit** `Build Unfinished Business for Linux, Windows and Android in CI` (Behebungen davor als eigene Commits bzw. als Merge von `ios-port`).

### Task 2: Desktop-Launcher – Spiel und UB-Ordner wählen

**Files:**
- Create: `src/game/UnfinishedBusiness/UB_Launcher.{h,cc}`, `UB_Launcher_unittest.cc` (in `src/game/UnfinishedBusiness/CMakeLists.txt`)
- Modify: `src/launcher/CMakeLists.txt` (`${CMAKE_SOURCE_DIR}/src/game/UnfinishedBusiness/UB_Launcher.cc` dazu, Include `src/game/UnfinishedBusiness`), `src/launcher/StracciatellaLauncher.{fl,cc,h}`, `src/launcher/Launcher.{h,cc}`, `rust/stracciatella_c_api/src/c/config.rs` (Getter und Test), `docs/unfinished-business/README.md` (Abschnitt „Einrichten“: Weg über den Launcher vor dem Weg über `ja2.json`)

**Interfaces:**
- Consumes: `UB::Campaign` aus `UB_Startup.h`, `UB::MOD_ID` aus `UnfinishedBusiness.h`, `EngineOptions_getUnfinishedBusinessDataDir`, `EngineOptions_hasUnfinishedBusinessDir`, `EngineOptions_setUnfinishedBusinessDir`, `checkIfRelativePathExists`.
- Produces (Rust C-API): `pub extern "C" fn EngineOptions_getUnfinishedBusinessDir(ptr: *const EngineOptions) -> *mut c_char` – der Wert aus `ja2.json` unaufgelöst, leer, wenn nicht gesetzt.
- Produces (`UB_Launcher.h`, Namensraum `UB`, nur `RustInterface.h`, `Types.h`, string_theory, `<vector>`):
  - `Campaign CampaignOfMods(std::vector<ST::string> const& mods);`
  - `std::vector<ST::string> ModsForCampaign(std::vector<ST::string> mods, Campaign campaign);` (Entscheidung 4)
  - `enum class UBDataProblem { None, NoDirectory, NoMapsSlf };` `UBDataProblem FindUBDataProblem(EngineOptions const* options);` – Ordner aus `EngineOptions_getUnfinishedBusinessDataDir`; kein Ordner → `NoDirectory`; kein `MAPS.SLF` (Schreibung egal, `checkIfRelativePathExists(dir, "maps.slf", true)`) → `NoMapsSlf`.
  - `extern char const LAUNCHER_MISSING_DATA[];` – Text aus Entscheidung 3 mit `{}` für den Ordner.

- [ ] **Step 1: Failing Rust-Test** in `config.rs`: `EngineOptions_getUnfinishedBusinessDir` gibt `""` bei Standard und `/ub` nach `EngineOptions_setUnfinishedBusinessDir("/ub")`; dazu in `ja2_json.rs` `unfinished_business_dir_with_spaces_survives_write` (`/Games/Unfinished Business/Data`). `cargo test --workspace unfinished_business` → FAIL, umsetzen, grün.
- [ ] **Step 2: Failing Unit-Tests `UBLauncher.*`:** `CampaignOfMods({}) == JaggedAlliance2`, `({"a","unfinished-business"}) == UnfinishedBusiness`; `ModsForCampaign({"a","b"}, UB) == {"unfinished-business","a","b"}`; `ModsForCampaignNoDuplicate`: `({"a","unfinished-business"}, UB)` unverändert; `ModsForCampaignKeepsOtherMods`: `({"unfinished-business","a","b"}, JA2) == {"a","b"}`; `FindUBDataProblemNoDirectory` (Spielordner `TempDir_create()`, nichts angelegt), `FindUBDataProblemNoMapsSlf` (`Data-UB` leer), `FindUBDataProblemNone` (`Data-UB/maps.SLF` als leere Datei, Schreibung absichtlich gemischt), `FindUBDataProblemOptionWins` (`unfinished_business_dir` auf einen Ordner mit `MAPS.SLF`, kein `Data-UB`); `LauncherSettingsRoundTrip`: `EngineOptions` mit Mods aus `ModsForCampaign({}, UB)` und UB-Ordner per `EngineOptions_write` in ein temporäres Home schreiben, mit `EngineOptions_create` lesen → Mod aktiv, `EngineOptions_getUnfinishedBusinessDir` gleich. `$BUILD/ja2 -unittests --gtest_filter='UBLauncher.*'` → FAIL.
- [ ] **Step 3: `UB_Launcher.cc` umsetzen**, Tests grün, alle Unit-Tests grün.
- [ ] **Step 4: Launcher-Oberfläche** nach Entscheidung 3: Widgets in `.fl` und in den erzeugten `StracciatellaLauncher.{cc,h}` gleich (Stil der vorhandenen erzeugten Zeilen, Kommentar oben bleibt); in `Launcher.cc` `initializeInputsFromDefaults` füllt `ubDirectoryInput` mit `EngineOptions_getUnfinishedBusinessDir` und `gameChoice` aus `CampaignOfMods`; Rückrufe `selectGame` (Mod-Listen neu füllen über eine neue `Launcher::setEnabledMods(std::vector<ST::string> const&)`, die die vorhandene Füll-Logik aus `initializeInputsFromDefaults` benutzt) und `openUBDirectorySelector` (wie `openGameDirectorySelector`, ohne `checkGameDirectoryForCommonMistakes`); die Mod-Knöpfe (`enableMods`, `disableMods`, `moveUp/Down`) stellen danach `gameChoice`; `writeJsonFile` und `startGame` wie Entscheidung 3.
- [ ] **Step 5: Launcher bauen, ohne ihn zu öffnen:** eigener Build-Ordner `../../build-ub-launcher` mit `-DLOCAL_FLTK_LIB=ON -DWITH_UNITTESTS=OFF` (lädt FLTK; schlägt das Laden fehl, nur `-fsyntax-only` für `Launcher.cc` und `StracciatellaLauncher.cc` mit den Flags aus der CI und das Ergebnis in die Übertragsliste, der Build kommt dann aus der CI). `./ja2-launcher -help` → Code 0. Geänderte C++-Dateien mit `-Werror=narrowing` (gcc) und `clang++-22 -fsyntax-only` aus `compile_commands.json`.
- [ ] **Step 6: Gegenprobe Spiel:** Selbsttests `boot`, `newgame` mit und ohne UB, `ub-data-missing` (Launcher ändert das Spiel nicht).
- [ ] **Step 7: README „Einrichten“:** zuerst der Launcher (Reiter „Data“: JA2-Ordner, UB-Ordner leer lassen, wenn `Data-UB` neben `Data` liegt; Reiter „Play“: „Game: Unfinished Business“, „Play“), dann der bisherige Weg über `ja2.json` für Linux ohne Launcher. Sichtprüfung des Launchers als Punkt für den Nutzer in die Übertragsliste.
- [ ] **Step 8: Commit** `Choose Unfinished Business and its folder in the launcher`, Push (CI baut den Launcher auf Linux und Windows).

### Task 3: Windows

**Files:**
- Modify: `.github/workflows/ub-ci.yml` (Schritte für `linux-mingw64`), `rust/stracciatella/src/config/engine_options.rs` oder `ja2_json.rs` (Windows-Test), `docs/unfinished-business/README.md` (Abschnitt „Unter Windows“)
- Modify, nur bei Fehlern unter wine: der betroffene Code

**Interfaces:**
- Consumes: `ub-ci.yml` aus Task 1, Launcher aus Task 2.

- [ ] **Step 1: Failing Windows-Test** `#[cfg(windows)] fn unfinished_business_dir_windows_path_is_found()`: temporärer Ordner mit Unterordner `Unfinished Business\Data`, `ja2.json` mit diesem Pfad als Backslash-Pfad (JSON-escaped), `EngineOptions` lesen → `unfinished_business_data_dir().is_dir()`; dazu `Data-UB` in gemischter Schreibung gefunden. Lokal nicht lauffähig (nur übersetzt mit `cargo check --tests`); läuft in Step 2.
- [ ] **Step 2: wine in der CI:** im Job `build` nur für `linux-mingw64` nach dem Build: `sudo apt-get install -y wine64` (ubuntu-24.04; Paketname ggf. `wine`), `WINEDEBUG=-all`; Schritt „Unit tests under wine“: im Ordner `ci-build` `wine ./ja2.exe -unittests` (fehlt eine DLL, etwa `SDL3.dll` oder libstdc++ der mingw-Laufzeit, über `WINEPATH` auf deren Ordner zeigen, nicht kopieren); Schritt „Rust tests under wine“: in `rust/` `CARGO_TARGET_X86_64_PC_WINDOWS_GNU_LINKER=x86_64-w64-mingw32-gcc CARGO_TARGET_X86_64_PC_WINDOWS_GNU_RUNNER=wine cargo test --workspace --target x86_64-pc-windows-gnu`. Push, Lauf beobachten.
- [ ] **Step 3: Fehlschläge einordnen:** Ein Test, der nur unter wine scheitert (Umgebung, nicht Windows: etwa fehlender Ordner `Documents`), wird mit Grund in der Übertragsliste notiert und im Schritt per `--gtest_filter=-<Test>` bzw. `--skip <test>` ausgenommen; ein echter Windows-Fehler in UB-Code (Pfadtrenner, Schreibung, `long` mit 32 Bit, `Windows.h`-Makro) wird auf dem UB-Branch behoben, in JA2-Code auf `ios-port`. Ziel: beide Schritte grün, `UB*`-, `UBLauncher.*`-, `MpegVideo*`-Tests laufen mit (Liste im Log prüfen).
- [ ] **Step 4: ZIP prüfen:** Artefakt `ub artifacts Linux mingw64` mit `gh run download` in den Scratch-Ordner holen, `tools/check-package.sh` → 0, `unzip -Z1` zeigt `ja2.exe`, `ja2-launcher.exe`, `mods/unfinished-business/manifest.json`, `unittests/`. Ergebnis in die Übertragsliste.
- [ ] **Step 5: README „Unter Windows“:** ZIP aus dem Lauf von `ub-ci.yml` (Actions → UB CI → letzter grüner Lauf → Artefakt „ub artifacts Linux mingw64“), entpacken, `ja2-launcher.exe` starten, Reiter „Data“ (JA2-Ordner, UB-Ordner oder `Data-UB` neben `Data`), Reiter „Play“ → „Unfinished Business“; Videos nach Entscheidung 5 (WSL: `tools/ub-convert-videos.sh /mnt/c/…`; Git for Windows; anderer Rechner mit `--out`); Einstellungen und `ja2.log` im Ordner `JA2` unter `%APPDATA%` (älter: Dokumente); Windows-Defender-Hinweis bei unsignierter `ja2.exe`; MSVC nicht gebaut. Prüfliste für das Gerät: Launcher, neues UB-Spiel bis H7, Absturzvideo, speichern/laden, JA2 daneben.
- [ ] **Step 6: Commit** `Test Unfinished Business on Windows under wine in CI`, Push.

### Task 4: Android

**Files:**
- Auf `ios-port` (reines JA2, eigener Commit, dann Merge): Create `android/app/src/main/java/io/github/ja2stracciatella/Ja2JsonFile.kt`, `android/app/src/test/java/io/github/ja2stracciatella/Ja2JsonFileTest.kt`; Modify `LauncherActivity.kt` (`saveJA2Json` benutzt `Ja2JsonFile.merge`; `onResume` zeigt die Ausnahme in einem `AlertDialog` mit `android.R.string.ok` statt eines `Toast`, weil die Meldungen mehrzeilig sind)
- Auf dem UB-Branch: Create `android/app/src/main/java/io/github/ja2stracciatella/UnfinishedBusiness.kt`, `android/app/src/test/java/io/github/ja2stracciatella/UnfinishedBusinessTest.kt`; Modify `Ja2Json.kt` (`@SerialName("mods") val mods: List<String>? = null`, `@SerialName("unfinished_business_dir") val unfinishedBusinessDir: String? = null`), `ConfigurationModel.kt` (`campaign: MutableLiveData<Campaign>`, `unfinishedBusinessDir: MutableLiveData<String?>`, `mods: MutableLiveData<List<String>>`), `LauncherActivity.kt` (laden/speichern, Prüfung vor dem Start), `ui/main/DataTabFragment.kt`, `res/layout/fragment_launcher_data_tab.xml`, `res/values/strings.xml`, `.github/workflows/ub-ci.yml` (Kotlin-Tests), `docs/unfinished-business/README.md` (Abschnitt „Auf Android“)

**Interfaces:**
- Produces (`Ja2JsonFile.kt`, `ios-port`): `object Ja2JsonFile { fun merge(existing: String?, known: Ja2Json, format: Json): String }` – liest `existing` als `JsonObject` (ungültig oder `null` → leer), ersetzt nur die Schlüssel, die `known` nicht `null` hat, behält alle anderen.
- Produces (`UnfinishedBusiness.kt`): `enum class Campaign { JAGGED_ALLIANCE_2, UNFINISHED_BUSINESS }`; `object UnfinishedBusiness { const val MOD_ID = "unfinished-business"; fun campaignOf(mods: List<String>?): Campaign; fun modsFor(mods: List<String>?, campaign: Campaign): List<String>; fun dataDir(gameDir: String?, ubDir: String?): File?; fun hasMapsSlf(dir: File): Boolean; fun showChoice(dataDirFound: Boolean, modInSettings: Boolean): Boolean }` – Regeln wie Entscheidung 4 und 6; `dataDir` gibt `File(ubDir)` zurück, wenn `ubDir` nicht leer ist und ein Ordner ist, sonst den Eintrag `Data-UB` (Schreibung egal) in `gameDir`, sonst `null`.

- [ ] **Step 1 (`ios-port`): Failing JUnit** `Ja2JsonFileTest`: `keepsUnknownKeys` (`{"mods":["x"],"unfinished_business_dir":"/ub","brightness":-1.0}` plus `Ja2Json(vanillaGameDir="/g")` → alle vier Schlüssel da, `game_dir == "/g"`), `replacesKnownKeys`, `invalidExistingIsIgnored` (`"nicht json"` → nur bekannte Schlüssel). Lokal nicht lauffähig (kein Gradle/`javac`): Test und Code schreiben, Push von `ios-port` startet keine CI dafür – deshalb in Step 6 im UB-Branch prüfen; der `ios-port`-Commit nennt das in der Nachricht nicht als geprüft.
- [ ] **Step 2 (`ios-port`): `Ja2JsonFile.merge` und `AlertDialog`** umsetzen, Commit `Keep settings the Android launcher does not know when it saves ja2.json`, dann `git merge ios-port` im UB-Branch.
- [ ] **Step 3: Failing JUnit `UnfinishedBusinessTest`:** `campaignOfEmpty` (JA2), `modsForAddsUbFirst` (`["a"]` → `["unfinished-business","a"]`), `modsForNoDuplicate`, `modsForKeepsOtherMods` (`["unfinished-business","a","b"]`, JA2 → `["a","b"]`), `dataDirOptionWins`, `dataDirFindsDataUbIgnoringCase` (`data-ub` in einem `TemporaryFolder`), `dataDirMissing` (`null`), `hasMapsSlfIgnoresCase`, `showChoiceTable` (`(false,false)` → false, sonst true).
- [ ] **Step 4: Umsetzen:** `UnfinishedBusiness.kt`; Laden/Speichern von `mods` und `unfinished_business_dir` in `LauncherActivity`; im Reiter „Data“ unter dem Speicherordner ein Abschnitt (Titel `@string/ub_section_title` „Unfinished Business“, Spinner `gameChoiceSpinner` mit „Jagged Alliance 2“/„Unfinished Business“, Text `ubDirValueText` mit Knopf `ubDirChooseButton` über `StorageChooser` wie beim Spielordner), sichtbar nach `showChoice`, neu geprüft, wenn sich Spiel- oder UB-Ordner ändert; die Wahl schreibt `mods` mit `modsFor`. In `startGame` nach `checkGameDirectoryForCommonMistakes`: UB gewählt und `dataDir == null` oder ohne `MAPS.SLF` → `AlertDialog` mit `@string/ub_missing_data_title` „Unfinished Business data not found“, `@string/ub_missing_data_description` „Choose the folder with MAPS.SLF, or copy it as Data-UB next to Data.“, Abbrechen/Weiter wie `checkForDataDir`. Kein C++-Code.
- [ ] **Step 5: Kotlin-Tests in die CI:** im Job `build` nur für `android` nach dem Build: `./android/gradlew -p android testDebugUnitTest -PbuildDir=$(pwd)/ci-build`; Testbericht bei Fehler als Artefakt (`ci-build/reports/tests`). APK-Prüfung aus Task 1 zeigt `assets/mods/unfinished-business/manifest.json`.
- [ ] **Step 6: Push, Lauf beobachten:** `Android` grün einschließlich `Ja2JsonFileTest` und `UnfinishedBusinessTest` (Anzahl der Tests im Log prüfen), APK-Prüfung 0. Kotlin-Fehler werden hier behoben (Fehler in `Ja2JsonFile` auf `ios-port`).
- [ ] **Step 7: README „Auf Android“:** APK aus „ub artifacts Android“ (Debug-Build, im Fork fehlt der Schlüssel für Release), `adb install -r <apk>` oder Datei aufs Gerät; `Data` und den UB-Datenordner samt umgewandelter Videos (am Rechner, Einrichten Schritt 3) als `Data-UB` in denselben Spielordner kopieren; im Launcher Reiter „Data“ Spielordner wählen, Abschnitt „Unfinished Business“ erscheint, „Unfinished Business“ wählen, Start; Bedienung per Touch wie auf dem iPad (Touch-Leiste); fehlende Videos werden übersprungen. Prüfliste für das Gerät wie Windows plus „Touch-Leiste: Speichern/Laden“ und „JA2 wählen, JA2-Spielstand laden“.
- [ ] **Step 8: Commit** `Choose Unfinished Business in the Android launcher`, Push.

### Task 5: macOS-Desktop und clang-Prüfung

**Files:**
- Modify: `docs/unfinished-business/README.md` (Abschnitt „Unter macOS“), `.github/workflows/ub-ci.yml` (Job `mac`: Bundle-Prüfung)

**Interfaces:**
- Consumes: Job `mac` aus Task 1, `tools/check-package.sh`.

- [ ] **Step 1: clang-22 über alle geänderten Dateien:** für jede seit `304eb1266` geänderte C++-Datei (`git diff --name-only 304eb1266 -- '*.cc' '*.h'`) den Befehl aus `../../build-ub-clang/compile_commands.json` mit `-fsyntax-only -Werror=narrowing -Wshorten-64-to-32` laufen lassen; neue Funde in UB-Code beheben (`-Wshorten-64-to-32` nur für die geänderten Dateien, Funde in unverändertem JA2-Code nur notieren). Ergebnis in die Übertragsliste.
- [ ] **Step 2: Bundle-Prüfung im Job `mac`:** nach dem Paketbau das `.dmg` mit `hdiutil attach -nobrowse -readonly` einhängen und `tools/check-package.sh "<mount>/JA2 Stracciatella.app/Contents/Resources"` (Pfad aus dem Bundle ablesen; das Skript nimmt Ordner), danach `hdiutil detach`.
- [ ] **Step 3: Ein Versuch macOS:** `gh workflow run ub-ci.yml -R yoshi5534/ja2-stracciatella --ref feature/unfinished-business -f macos=true -f mac_runner=macos-15`; nach 15 Minuten ohne Runner `gh run cancel` und einmal `-f mac_runner=macos-15-intel`. Läuft er, Fehler beheben wie Task 1 Step 6 (clang-Fehler in UB-Code hier, JA2-Code auf `ios-port`). Kein Runner: kein Abbruchgrund, Stand in die Übertragsliste.
- [ ] **Step 4: README „Unter macOS“:** Bundle aus „ub artifacts macOS …“ (nur wenn der Lauf gebaut hat, sonst Hinweis „erst nach einem Lauf mit macOS“), Gatekeeper (Rechtsklick → Öffnen), Launcher wie Windows/Linux, Einstellungen in `~/.ja2`, Videos mit dem Skript (Homebrew `ffmpeg` und `python3`).
- [ ] **Step 5: Commit** `Check the macOS bundle and clang builds of Unfinished Business`, Push.

### Task 6: Abnahme und Dokumentation

**Files:**
- Modify: `docs/unfinished-business/progress.md` (neuer Abschnitt „Etappe 7: alle Plattformen“ über „Etappe 6: iPad“, Bekannte Grenzen), `docs/unfinished-business/naechste-schritte.md`, `docs/unfinished-business/README.md` (Stand, Übersicht der Plattformen), `docs/superpowers/specs/2026-12-13-unfinished-business-design.md` (Etappentabelle Zeile 7 ergänzen, Nicht-Ziel Android/Windows als durch Etappe 7 ersetzt markieren)

**Interfaces:**
- Consumes: alles aus Task 1-5, die Übertragsliste.

- [ ] **Step 1: Kein neuer Zustand:** `git diff 304eb1266 -- src/game` zeigt keinen neuen `ub.*`-Schlüssel; `migration` grün.
- [ ] **Step 2: Gesamtabnahme lokal:** gcc-Build ohne neue Warnungen, clang-22-Build und dessen Unit-Tests, jede seit `304eb1266` geänderte C++-Datei mit `-Werror=narrowing`, `cargo test --workspace`, `cargo fmt --check`, `cargo clippy … -D warnings`, alle Unit-Tests, alle Selbsttests aus der README-Liste mit und ohne UB, die Touch-Läufe aus Etappe 6, `restart`, `ub-data-missing`, `ending-missing`, `helicrash`, `check-package`; `ja2-launcher -help` aus Task 2; ein vorhandener JA2-Spielstand lädt (`load`). Seltene Fehlschläge (`firstbattle`) wie in 5g behandeln.
- [ ] **Step 3: Gesamtabnahme CI:** letzter Lauf von `ub-ci.yml` auf dem Abnahme-Commit: `Linux`, `Linux mingw64` (mit wine-Tests), `Android` (mit Kotlin-Tests), `lint` grün, Paketprüfung 0 für AppImage, ZIP, APK. `mac` und `ios.yml` je ein Versuch nach Task 5 Step 3; Ergebnis (Lauf-ID, grün/rot/kein Runner) in progress.md.
- [ ] **Step 4: progress.md „Etappe 7“:** Tabelle aus Entscheidung 1 mit dem erreichten Stand je Zelle, Launcher (Entscheidung 3/4), Windows (5, wine-Ausnahmen mit Grund), Android (6), macOS (7), Paketprüfung (8), Behebungen mit Commit (UB-Code; JA2-Fehler unter „Fehler von JA2, hier behoben“ mit Commit auf `ios-port`), Punkte der Übertragsliste. Bekannte Grenzen: MSVC nicht gebaut; Windows, macOS und Android ohne Selbsttests mit Originaldaten (nur Linux); macOS ohne Lauf, falls kein Runner; Android-APK nur Debug.
- [ ] **Step 5: naechste-schritte.md:** Etappe 7 umgesetzt (Stand je Plattform), Prüfung durch den Nutzer je Gerät (Prüflisten aus Task 3 Step 5, Task 4 Step 7, Task 5 Step 4 und Etappe 6), macOS-/iOS-Lauf wiederholen, wenn Runner frei sind. **Fragen an den Nutzer** (siehe unten) dazu; die älteren Fragen bleiben.
- [ ] **Step 6: README:** Stand-Absatz um Etappe 7, Übersicht „Plattformen“ mit Verweisen auf „Einrichten“ (Linux), „Unter Windows“, „Unter macOS“, „Auf Android“, „Auf dem iPad“, neue Tests (`check-package`, `UBLauncher.*`) in der Testliste.
- [ ] **Step 7: Commit** `Document stage 7 of Unfinished Business`, Push des UB-Branchs (und von `ios-port`, falls dort etwas behoben wurde).

## Fragen an den Nutzer (nicht blockierend, in naechste-schritte.md)

1. mingw-w64 und wine lokal installieren (`sudo apt install mingw-w64 g++-mingw-w64-x86-64-posix wine`, `rustup target add x86_64-pc-windows-gnu`)? Dann ließe sich Windows auch lokal bauen und mit Selbsttests unter wine prüfen; ohne bleibt es bei der CI.
2. Android: Wahl im Launcher (so umgesetzt, gespeichert) oder zusätzlich die Startfrage wie auf dem iPad?
3. Ein Umwandlungsweg für Videos ohne Bash unter Windows (PowerShell-Skript) nötig, oder reichen WSL/Git for Windows/anderer Rechner?
4. Release-signiertes APK (braucht einen eigenen Schlüssel als Secret im Fork) oder reicht das Debug-APK?
